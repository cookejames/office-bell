# Terraform backend configuration
# Note: This requires the S3 bucket and DynamoDB table to be created first
# Run terraform/backend/main.tf to create these resources

terraform {
  backend "s3" {
    bucket         = "office-doorbell-terraform-state-bucket"
    key            = "terraform.tfstate"
    region         = "us-east-1"
    dynamodb_table = "office-doorbell-terraform-state-lock"
    encrypt        = true
  }
}
