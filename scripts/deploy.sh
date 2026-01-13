#!/bin/bash
set -e

echo "🚀 Deploying Office Doorbell Infrastructure..."

# Navigate to terraform directory
cd "$(dirname "$0")/../terraform"

# Initialize Terraform if needed
if [ ! -d ".terraform" ]; then
    echo "📦 Initializing Terraform..."
    terraform init
fi

# Create Lambda deployment package
echo "📦 Creating Lambda deployment package..."
cd ../lambda
rm -f doorbell_handler.zip
if [ ! -d "node_modules" ]; then
  echo "Installing npm dependencies..."
  npm install --production
fi
zip -r doorbell_handler.zip . -x "*.git*" "*.zip" "node_modules/.bin/*" "*.md" "package-lock.json"
cd ../terraform

# Plan and apply
echo "📋 Planning Terraform changes..."
terraform plan -out=tfplan

echo "🔨 Applying Terraform changes..."
terraform apply tfplan

# Save outputs
echo "💾 Saving outputs..."
terraform output -json > ../outputs.json

echo "✅ Deployment complete!"
echo ""
echo "📝 Next steps:"
echo "1. Copy the lambda_function_url from outputs.json to your Slack app"
echo "2. Update esp32/src/main.cpp with the IoT endpoint and certificates"
echo "3. Deploy the ESP32 firmware using PlatformIO"
