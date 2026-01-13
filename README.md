# Office Doorbell - ESP32 Slack Integration

This project creates a doorbell system that plays a chime on an M5Stack Echo ESP32 device when a Slack command (`/bell`) is used. The architecture uses AWS Lambda, AWS IoT Core MQTT, and an ESP32 microcontroller.

## Architecture

```
Slack Command (/bell)
    ↓
AWS Lambda (Function URL)
    ↓
AWS IoT Core MQTT
    ↓
ESP32 (M5Stack Echo) → Plays Chime
```

## Prerequisites

- AWS Account with appropriate permissions
- Terraform >= 1.0
- AWS CLI configured
- Slack workspace with ability to create slash commands
- M5Stack Echo ESP32 device
- PlatformIO (for ESP32 development)

## Setup Instructions

### 1. Set Up Terraform Backend (First Time Only)

Before deploying the main infrastructure, you need to create the S3 bucket and DynamoDB table for Terraform state storage.

**Option A: Using the setup script (recommended):**
```bash
./scripts/setup-backend.sh
```

**Option B: Manual setup:**
1. Navigate to the backend directory:
```bash
cd terraform/backend
```

2. Initialize and apply the backend resources:
```bash
terraform init
terraform apply
```

3. Note the bucket name and table name from the outputs (defaults are used in `backend.tf`)

4. If you used custom names, update `terraform/backend.tf` with your bucket and table names

5. Navigate back to the main terraform directory:
```bash
cd ..
```

**Note:** The backend uses S3 for state storage and DynamoDB for state locking to prevent concurrent modifications.

### 2. Deploy AWS Infrastructure

1. Navigate to the terraform directory:
```bash
cd terraform
```

2. Initialize Terraform (this will now use the S3 backend):
```bash
terraform init
```

3. Review and customize variables in `variables.tf` if needed

4. Deploy the infrastructure:
```bash
terraform apply
```

5. Save the outputs:
```bash
terraform output -json > ../outputs.json
```

Important outputs:
- `lambda_function_url`: URL for Slack webhook
- `iot_endpoint`: AWS IoT endpoint
- `esp32_certificate_pem`: Certificate for ESP32
- `esp32_private_key`: Private key for ESP32

### 2. Configure Slack Slash Command

1. Go to [Slack API Apps](https://api.slack.com/apps)
2. Create a new app or select existing app
3. Navigate to "Slash Commands"
4. Create a new command:
   - Command: `/bell`
   - Request URL: Use the `lambda_function_url` from Terraform output
   - Short Description: "Ring the office doorbell"
   - Usage Hint: (optional)
5. Install the app to your workspace
6. Copy the "Verification Token" (if using Slack's verification)

### 3. Configure ESP32 Code

1. Install PlatformIO if you haven't already:
```bash
pip install platformio
```

2. Navigate to the ESP32 directory:
```bash
cd esp32
```

3. Update `src/main.cpp` with your configuration:
   - Replace `YOUR_WIFI_SSID` with your WiFi network name
   - Replace `YOUR_WIFI_PASSWORD` with your WiFi password
   - Replace `YOUR_IOT_ENDPOINT` with the IoT endpoint from Terraform output
   - Replace `YOUR_CERTIFICATE_HERE` with the certificate from Terraform output
   - Replace `YOUR_PRIVATE_KEY_HERE` with the private key from Terraform output

4. Build and upload to your M5Stack Echo:
```bash
pio run -t upload
```

5. Monitor serial output:
```bash
pio device monitor
```

### 4. Test the System

1. In Slack, type `/bell` in any channel
2. You should see a response: "🔔 Doorbell rung by [username]!"
3. The ESP32 should play the doorbell chime

## Project Structure

```
office-doorbell/
├── terraform/           # Infrastructure as Code
│   ├── main.tf         # Main Terraform configuration
│   ├── variables.tf    # Variable definitions
│   └── outputs.tf      # Output definitions
├── lambda/             # AWS Lambda function
│   ├── doorbell_handler.js
│   └── package.json
├── esp32/              # ESP32 firmware
│   ├── src/
│   │   └── main.cpp
│   └── platformio.ini
└── README.md
```

## Customization

### Change the Chime Sound

Edit the `playChime()` function in `esp32/src/main.cpp` to customize the doorbell sound. You can:
- Change frequency: `chime_frequency`
- Change duration: `chime_duration`
- Change pattern: Modify the tone sequence
- Add more complex melodies

### Change MQTT Topic

Update the `mqtt_topic` variable in:
- `terraform/variables.tf`
- `lambda/doorbell_handler.py`
- `esp32/src/main.cpp`

### Add Slack Verification

If you want to verify Slack requests, update the Lambda function to check the verification token.

## Troubleshooting

### ESP32 Won't Connect to WiFi
- Verify SSID and password are correct
- Check WiFi signal strength
- Ensure 2.4GHz WiFi (ESP32 doesn't support 5GHz)

### ESP32 Won't Connect to AWS IoT
- Verify certificate and private key are correctly pasted
- Check that the IoT endpoint is correct
- Ensure the certificate is active in AWS IoT Console
- Check serial monitor for error messages

### Lambda Function Not Working
- Check CloudWatch Logs for errors
- Verify IAM permissions
- Ensure IoT endpoint environment variable is set correctly

### Slack Command Not Responding
- Verify the Function URL is correct in Slack app settings
- Check Lambda logs in CloudWatch
- Ensure Lambda function has proper permissions

## Security Notes

- Never commit certificates or private keys to version control
- Consider using AWS Secrets Manager for sensitive data
- Use Slack's verification token for production
- Consider adding authentication to the Lambda Function URL
- Regularly rotate IoT certificates

## Cleanup

To remove all AWS resources:
```bash
cd terraform
terraform destroy
```

## License

MIT
