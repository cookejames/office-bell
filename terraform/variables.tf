variable "aws_region" {
  description = "AWS region for resources"
  type        = string
  default     = "us-east-1"
}

variable "project_name" {
  description = "Project name prefix for resources"
  type        = string
  default     = "office-doorbell"
}

variable "mqtt_topic" {
  description = "MQTT topic for doorbell messages"
  type        = string
  default     = "doorbell/ring"
}

variable "esp32_thing_name" {
  description = "Name of the IoT Thing for ESP32"
  type        = string
  default     = "m5stack-echo-doorbell"
}

variable "slack_signing_secret" {
  description = "Slack signing secret for request verification (get from Slack app settings)"
  type        = string
  sensitive   = true
  default     = ""
}
