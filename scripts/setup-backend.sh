#!/bin/bash
set -e

echo "🔧 Setting up Terraform backend (S3 bucket and DynamoDB table)..."

# Navigate to backend directory
cd "$(dirname "$0")/../terraform/backend"

# Check if backend resources already exist
if terraform state list 2>/dev/null | grep -q "aws_s3_bucket.terraform_state"; then
    echo "⚠️  Backend resources already exist. Skipping setup."
    echo "   If you want to recreate them, run: cd terraform/backend && terraform destroy && terraform apply"
    exit 0
fi

# Initialize Terraform
echo "📦 Initializing Terraform..."
terraform init

# Apply backend resources
echo "🔨 Creating S3 bucket and DynamoDB table for Terraform state..."
terraform apply

echo "✅ Backend setup complete!"
echo ""
echo "📝 Next steps:"
echo "1. Navigate to terraform directory: cd ../.."
echo "2. Run terraform init to migrate to S3 backend"
echo "3. Continue with main infrastructure deployment"
