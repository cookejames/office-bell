#!/bin/bash
set -e

OUTPUTS_FILE="outputs.json"

if [ ! -f "$OUTPUTS_FILE" ]; then
    echo "❌ Error: outputs.json not found. Run terraform apply first."
    exit 1
fi

echo "📋 Extracting certificates and configuration from Terraform outputs..."

# Extract values using jq (if available) or Python
if command -v jq &> /dev/null; then
    IOT_ENDPOINT=$(jq -r '.iot_endpoint.value' "$OUTPUTS_FILE")
    CERT_PEM=$(jq -r '.esp32_certificate_pem.value' "$OUTPUTS_FILE")
    PRIVATE_KEY=$(jq -r '.esp32_private_key.value' "$OUTPUTS_FILE")
else
    echo "⚠️  jq not found, using Python to extract..."
    IOT_ENDPOINT=$(python3 -c "import json; print(json.load(open('$OUTPUTS_FILE'))['iot_endpoint']['value'])")
    CERT_PEM=$(python3 -c "import json; print(json.load(open('$OUTPUTS_FILE'))['esp32_certificate_pem']['value'])")
    PRIVATE_KEY=$(python3 -c "import json; print(json.load(open('$OUTPUTS_FILE'))['esp32_private_key']['value'])")
fi

echo ""
echo "📝 AWS IoT Endpoint:"
echo "$IOT_ENDPOINT"
echo ""
echo "📝 Certificate PEM:"
echo "$CERT_PEM"
echo ""
echo "📝 Private Key:"
echo "$PRIVATE_KEY"
echo ""
echo "💡 Copy these values into esp32/src/main.cpp:"
echo "   - Replace YOUR_IOT_ENDPOINT with: $IOT_ENDPOINT"
echo "   - Replace YOUR_CERTIFICATE_HERE with the certificate above"
echo "   - Replace YOUR_PRIVATE_KEY_HERE with the private key above"
