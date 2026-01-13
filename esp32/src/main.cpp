#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <MQTTClient.h>
#include <ArduinoJson.h>
#include <M5Unified.h>
#include <string.h>
#include "config.h"

WiFiClientSecure net;
MQTTClient client = MQTTClient(512);

// Configuration is loaded from config.h
// All secrets and settings are defined there

void playChime() {
  Serial.println("Starting chime sequence...");
  
  // Ensure speaker is enabled and set volume
  M5.Speaker.setVolume(255);  // Set to max volume (0-255)
  
  // Play chimes in a loop
  for (int i = 0; i < CHIME_REPEAT_COUNT; i++) {
    Serial.printf("Playing tone %d/%d: %d Hz for %d ms\n", 
                  i + 1, CHIME_REPEAT_COUNT, CHIME_FREQUENCY, CHIME_DURATION);
    M5.Speaker.tone(CHIME_FREQUENCY, CHIME_DURATION);
    
    // Wait for tone to finish, plus interval (except for last tone)
    if (i < CHIME_REPEAT_COUNT - 1) {
      delay(CHIME_DURATION + CHIME_INTERVAL);
    } else {
      delay(CHIME_DURATION);  // Last tone, no interval needed
    }
  }
  
  Serial.println("Chime sequence complete");
}

void connectWiFi() {
  Serial.printf("Connecting to WiFi: %s\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWiFi connected! IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nWiFi connection failed!");
    while (1) delay(1000); // Halt on failure
  }
}

void connectAWS() {
  Serial.println("Setting up SSL certificates...");
  
  // Debug: Verify key format
  Serial.println("Verifying private key format...");
  Serial.printf("Key length: %d bytes\n", strlen(PRIVATE_KEY));
  
  // Check if key has proper headers
  if (strstr(PRIVATE_KEY, "-----BEGIN RSA PRIVATE KEY-----") == NULL) {
    Serial.println("ERROR: Private key missing BEGIN header!");
    return;
  }
  if (strstr(PRIVATE_KEY, "-----END RSA PRIVATE KEY-----") == NULL) {
    Serial.println("ERROR: Private key missing END footer!");
    return;
  }
  Serial.println("Private key format verified");
  
  // Verify certificate format
  if (strstr(CERTIFICATE_PEM_CRT, "-----BEGIN CERTIFICATE-----") == NULL) {
    Serial.println("ERROR: Certificate missing BEGIN header!");
    return;
  }
  Serial.println("Certificate format verified");
  
  // Create a new secure client to ensure clean state
  net = WiFiClientSecure();
  
  // Set certificates in the order that works best for ESP32
  // IMPORTANT: Set private key BEFORE certificate on ESP32
  Serial.println("Setting private key first...");
  net.setPrivateKey(PRIVATE_KEY);
  delay(50);
  
  Serial.println("Setting device certificate...");
  net.setCertificate(CERTIFICATE_PEM_CRT);
  delay(50);
  
  Serial.println("Setting CA certificate...");
  net.setCACert(ROOT_CA);
  delay(50);

  Serial.println("All certificates configured");

  // Connect to AWS IoT
  client.begin(AWS_IOT_ENDPOINT, 8883, net);
  client.setKeepAlive(30);

  Serial.println("Connecting to AWS IoT...");
  Serial.printf("Endpoint: %s\n", AWS_IOT_ENDPOINT);

  int attempts = 0;
  while (!client.connect(CLIENT_ID) && attempts < 10) {
    Serial.print(".");
    delay(1000);
    attempts++;
    
    // Print error details on each attempt
    int error = client.lastError();
    if (error != 0) {
      Serial.printf("\nConnection attempt %d failed with error: %d\n", attempts, error);
    }
  }

  if (client.connected()) {
    Serial.println("\nConnected to AWS IoT!");
    client.subscribe(MQTT_TOPIC);
    Serial.printf("Subscribed to: %s\n", MQTT_TOPIC);
  } else {
    Serial.println("\nAWS IoT connection failed!");
    Serial.printf("Error code: %d\n", client.lastError());
    Serial.println("Common issues:");
    Serial.println("1. Private key format - ensure it's BEGIN RSA PRIVATE KEY");
    Serial.println("2. Certificate mismatch - ensure cert matches the private key");
    Serial.println("3. Network connectivity - check WiFi connection");
    Serial.println("4. AWS IoT endpoint - verify the endpoint is correct");
    while (1) delay(1000); // Halt on failure
  }
}

void messageHandler(String &topic, String &payload) {
  Serial.printf("Message received on topic: %s\n", topic.c_str());
  Serial.printf("Payload: %s\n", payload.c_str());

  // Parse JSON payload
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, payload);

  if (error) {
    Serial.printf("JSON parse error: %s\n", error.c_str());
    return;
  }

  const char* action = doc["action"];
  if (action && strcmp(action, "ring") == 0) {
    Serial.println("Playing doorbell chime...");
    playChime();
    
    const char* triggered_by = doc["triggered_by"];
    if (triggered_by) {
      Serial.printf("Rung by: %s\n", triggered_by);
    }
  }
}

void setup() {
  // Initialize serial console
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\nOffice Doorbell");
  Serial.println("Initializing...\n");

  // Initialize M5Stack (for speaker only)
  auto cfg = M5.config();
  M5.begin(cfg);
  
  // Initialize and test speaker
  Serial.println("Initializing speaker...");
  auto spk_cfg = M5.Speaker.config();
  spk_cfg.magnification = 32;
  M5.Speaker.config(spk_cfg);

  M5.Speaker.begin();
  M5.Speaker.setVolume(255);  // Set volume (0-255)
  Serial.println("Speaker initialized");
  
  // Play a test tone to verify speaker works
  Serial.println("Playing test tone...");
  M5.Speaker.tone(800, 200);  // A4 note for 200ms
  delay(300);
  Serial.println("Test tone complete");

  // Connect to WiFi
  connectWiFi();

  // Connect to AWS IoT
  connectAWS();

  // Set message handler
  client.onMessage(messageHandler);

  Serial.println("\nReady! Waiting for doorbell...");
}

void loop() {
  client.loop();
  delay(10); // Small delay to prevent watchdog issues

  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected! Reconnecting...");
    connectWiFi();
    connectAWS();
  }

  // Check MQTT connection
  if (!client.connected()) {
    Serial.println("MQTT disconnected! Reconnecting...");
    connectAWS();
  }
}
