terraform {
  required_version = ">= 1.0"
  required_providers {
    aws = {
      source  = "hashicorp/aws"
      version = "~> 5.0"
    }
    null = {
      source  = "hashicorp/null"
      version = "~> 3.0"
    }
    archive = {
      source  = "hashicorp/archive"
      version = "~> 2.0"
    }
  }
}

provider "aws" {
  region = var.aws_region
}

# IoT Core Policy for Lambda to publish messages
resource "aws_iot_policy" "lambda_publish_policy" {
  name = "${var.project_name}-lambda-publish-policy"

  policy = jsonencode({
    Version = "2012-10-17"
    Statement = [
      {
        Effect = "Allow"
        Action = [
          "iot:Publish"
        ]
        Resource = "arn:aws:iot:${var.aws_region}:${data.aws_caller_identity.current.account_id}:topic/${var.mqtt_topic}"
      }
    ]
  })
}

# IoT Core Policy for ESP32 to connect and subscribe
resource "aws_iot_policy" "esp32_policy" {
  name = "${var.project_name}-esp32-policy"

  policy = jsonencode({
    Version = "2012-10-17"
    Statement = [
      {
        Effect = "Allow"
        Action = [
          "iot:Connect"
        ]
        Resource = "arn:aws:iot:${var.aws_region}:${data.aws_caller_identity.current.account_id}:client/${var.esp32_thing_name}"
      },
      {
        Effect = "Allow"
        Action = [
          "iot:Subscribe"
        ]
        Resource = "arn:aws:iot:${var.aws_region}:${data.aws_caller_identity.current.account_id}:topicfilter/${var.mqtt_topic}"
      },
      {
        Effect = "Allow"
        Action = [
          "iot:Receive"
        ]
        Resource = "arn:aws:iot:${var.aws_region}:${data.aws_caller_identity.current.account_id}:topic/${var.mqtt_topic}"
      }
    ]
  })
}

# IoT Thing for ESP32
resource "aws_iot_thing" "esp32" {
  name = var.esp32_thing_name
}

# IoT Thing Principal Attachment (will be created after certificate)
resource "aws_iot_thing_principal_attachment" "esp32" {
  thing     = aws_iot_thing.esp32.name
  principal = aws_iot_certificate.esp32.arn
}

# IoT Certificate for ESP32
resource "aws_iot_certificate" "esp32" {
  active = true
}

# Attach IoT policy to certificate
resource "aws_iot_policy_attachment" "esp32" {
  policy = aws_iot_policy.esp32_policy.name
  target = aws_iot_certificate.esp32.arn
}

# IAM role for Lambda
resource "aws_iam_role" "lambda_role" {
  name = "${var.project_name}-lambda-role"

  assume_role_policy = jsonencode({
    Version = "2012-10-17"
    Statement = [
      {
        Action = "sts:AssumeRole"
        Effect = "Allow"
        Principal = {
          Service = "lambda.amazonaws.com"
        }
      }
    ]
  })
}

# IAM policy for Lambda to publish to IoT
resource "aws_iam_role_policy" "lambda_iot_policy" {
  name = "${var.project_name}-lambda-iot-policy"
  role = aws_iam_role.lambda_role.id

  policy = jsonencode({
    Version = "2012-10-17"
    Statement = [
      {
        Effect = "Allow"
        Action = [
          "iot:Publish"
        ]
        Resource = "arn:aws:iot:${var.aws_region}:${data.aws_caller_identity.current.account_id}:topic/${var.mqtt_topic}"
      },
      {
        Effect = "Allow"
        Action = [
          "logs:CreateLogGroup",
          "logs:CreateLogStream",
          "logs:PutLogEvents"
        ]
        Resource = "arn:aws:logs:*:*:*"
      }
    ]
  })
}

# Lambda function
resource "aws_lambda_function" "doorbell_handler" {
  filename         = "../lambda/doorbell_handler.zip"
  function_name    = "${var.project_name}-doorbell-handler"
  role            = aws_iam_role.lambda_role.arn
  handler         = "doorbell_handler.handler"
  source_code_hash = data.archive_file.lambda_zip.output_base64sha256
  runtime         = "nodejs22.x"
  timeout         = 10

  environment {
    variables = {
      IOT_ENDPOINT        = data.aws_iot_endpoint.endpoint.endpoint_address
      MQTT_TOPIC          = var.mqtt_topic
      SLACK_SIGNING_SECRET = var.slack_signing_secret
    }
  }
}

# Lambda Function URL
resource "aws_lambda_function_url" "doorbell_url" {
  function_name      = aws_lambda_function.doorbell_handler.function_name
  authorization_type = "NONE"

  cors {
    allow_credentials = false
    allow_origins     = ["*"]
    allow_methods     = ["POST"]
    allow_headers     = ["content-type"]
    expose_headers    = []
    max_age           = 0
  }
}

# Data sources
data "aws_caller_identity" "current" {}

data "aws_iot_endpoint" "endpoint" {
  endpoint_type = "iot:Data-ATS"
}

data "archive_file" "lambda_zip" {
  type        = "zip"
  source_dir  = "../lambda"
  output_path = "../lambda/doorbell_handler.zip"
  excludes    = ["doorbell_handler.zip", ".git", "package-lock.json"]
  depends_on  = [null_resource.lambda_npm_install]
}

# Install npm dependencies before packaging
resource "null_resource" "lambda_npm_install" {
  triggers = {
    package_json = filemd5("../lambda/package.json")
    handler_js   = filemd5("../lambda/doorbell_handler.js")
  }

  provisioner "local-exec" {
    command     = "npm install --production"
    working_dir = "../lambda"
  }
}

# Outputs
output "lambda_function_url" {
  value       = aws_lambda_function_url.doorbell_url.function_url
  description = "Lambda Function URL for Slack webhook"
}

output "iot_endpoint" {
  value       = data.aws_iot_endpoint.endpoint.endpoint_address
  description = "AWS IoT endpoint address"
}

output "esp32_certificate_pem" {
  value     = aws_iot_certificate.esp32.certificate_pem
  sensitive = true
}

output "esp32_private_key" {
  value     = aws_iot_certificate.esp32.private_key
  sensitive = true
}

output "esp32_public_key" {
  value     = aws_iot_certificate.esp32.public_key
  sensitive = true
}

output "ca_certificate" {
  value     = data.aws_iot_endpoint.endpoint.endpoint_address
  description = "Use Amazon Root CA 1 certificate (see README)"
}
