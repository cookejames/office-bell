// Copy this file to config.h and fill in your values
// config.h is in .gitignore and won't be committed

#ifndef CONFIG_H
#define CONFIG_H

// WiFi credentials
// Set WIFI_ENTERPRISE_ENABLED to true to use WPA2 Enterprise (PEAP/MSCHAPV2)
// Set to false for regular WPA2/WPA3
const bool WIFI_ENTERPRISE_ENABLED = false;
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// WiFi Enterprise credentials (only used if WIFI_ENTERPRISE_ENABLED is true)
const char* WIFI_ENTERPRISE_USERNAME = "YOUR_USERNAME";
const char* WIFI_ENTERPRISE_PASSWORD = "YOUR_PASSWORD";

// AWS IoT configuration
const char* AWS_IOT_ENDPOINT = "YOUR_IOT_ENDPOINT.iot.REGION.amazonaws.com";
const char* MQTT_TOPIC = "doorbell/ring";
const char* CLIENT_ID = "m5stack-echo-doorbell";

// Certificate and private key - update these after Terraform deployment
const char* CERTIFICATE_PEM_CRT = R"EOF(
-----BEGIN CERTIFICATE-----
YOUR_CERTIFICATE_HERE
-----END CERTIFICATE-----
)EOF";

// Private key - must be PKCS#1 format (BEGIN RSA PRIVATE KEY)
// CRITICAL: Ensure this key matches the certificate above
const char* PRIVATE_KEY = R"EOF(
-----BEGIN RSA PRIVATE KEY-----
YOUR_PRIVATE_KEY_HERE
-----END RSA PRIVATE KEY-----
)EOF";

// Amazon Root CA 1 - This is the standard AWS IoT root CA
const char* ROOT_CA = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF
ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6
b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL
MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv
b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj
ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM
9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw
IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6
VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L
93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm
jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC
AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA
A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI
U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs
N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv
o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU
5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy
rqXRfboQnoZsG4q5WTP468SQvvG5
-----END CERTIFICATE-----
)EOF";

// Doorbell chime configuration
const int CHIME_FREQUENCY = 800;  // Hz
const int CHIME_DURATION = 300;   // milliseconds
const int CHIME_INTERVAL = 200;   // milliseconds between chimes
const int CHIME_REPEAT_COUNT = 5; // Number of times to play the chime

// RGB LED configuration
const int LED_PIN = 27;  // GPIO pin for SK6812 RGB LED (G27)
const int NUM_LEDS = 1;  // Number of LEDs in the strip

#endif // CONFIG_H
