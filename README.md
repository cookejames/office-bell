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

4. **Get your Slack Signing Secret** (see step 2.1 below) before deploying

5. Deploy the infrastructure with the Slack signing secret:
```bash
terraform apply -var="slack_signing_secret=your_slack_signing_secret_here"
```

   Or create a `terraform.tfvars` file:
```hcl
slack_signing_secret = "your_slack_signing_secret_here"
```
   Then deploy:
```bash
terraform apply
```

6. Save the outputs:
```bash
terraform output -json > ../outputs.json
```

Important outputs:
- `lambda_function_url`: URL for Slack webhook
- `iot_endpoint`: AWS IoT endpoint
- `esp32_certificate_pem`: Certificate for ESP32
- `esp32_private_key`: Private key for ESP32

**Note:** The Slack signing secret is required for request verification. The Lambda function will reject requests that don't have a valid Slack signature.

### 2.1. Get Slack Signing Secret

1. Go to [Slack API Apps](https://api.slack.com/apps)
2. Create a new app or select existing app
3. Navigate to **Basic Information** → **App Credentials**
4. Copy the **Signing Secret** (starts with something like `a1b2c3d4e5f6...`)
5. Save this secret - you'll need it for Terraform deployment

### 2.2. Configure Slack Slash Command

1. In your Slack app, navigate to **Slash Commands**
2. Create a new command:
   - Command: `/bell`
   - Request URL: Use the `lambda_function_url` from Terraform output
   - Short Description: "Ring the office doorbell"
   - Usage Hint: (optional)
3. **Install the app to your workspace** (if not already installed)
4. The Lambda function will automatically verify requests using the signing secret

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
- `lambda/doorbell_handler.js`
- `esp32/src/main.cpp`

### Slack Signature Verification

The Lambda function automatically verifies all incoming requests using Slack's signature verification. This ensures that:
- Requests actually come from Slack
- Requests haven't been tampered with
- Replay attacks are prevented (requests older than 5 minutes are rejected)

The signing secret is configured via the `slack_signing_secret` Terraform variable and stored as an environment variable in the Lambda function.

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
- Check Lambda logs in CloudWatch for signature verification errors
- Ensure the `SLACK_SIGNING_SECRET` environment variable is set correctly
- Verify Lambda function has proper permissions
- Check that the signing secret matches the one in your Slack app settings

## Security Notes

- **Never commit certificates, private keys, or signing secrets to version control**
- The `terraform.tfvars` file (if used) should be in `.gitignore`
- Slack signature verification is enabled by default - all requests are verified
- The signing secret is stored as a sensitive Terraform variable and Lambda environment variable
- Consider using AWS Secrets Manager for sensitive data in production
- Consider adding authentication to the Lambda Function URL for additional security
- Regularly rotate IoT certificates and Slack signing secrets
- The Lambda function rejects requests with invalid signatures or timestamps older than 5 minutes

## Cleanup

To remove all AWS resources:
```bash
cd terraform
terraform destroy
```