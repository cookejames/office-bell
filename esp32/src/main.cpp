#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <MQTTClient.h>
#include <ArduinoJson.h>
#include <M5Unified.h>
#include <string.h>
#include <FastLED.h>
#include "config.h"

// ESP-IDF includes for WiFi Enterprise
#include "esp_wifi.h"
#include "esp_wpa2.h"
#include "esp_event.h"

WiFiClientSecure net;
MQTTClient client = MQTTClient(512);

// RGB LED configuration
// LED_PIN and NUM_LEDS are defined in config.h
CRGB leds[NUM_LEDS];

// Speaker volume (0-255)
int speakerVolume = 255;

// Configuration is loaded from config.h
// All secrets and settings are defined there

void updateLEDStatus() {
  bool wifiConnected = (WiFi.status() == WL_CONNECTED);
  bool mqttConnected = client.connected();
  
  if (wifiConnected && mqttConnected) {
    // White: Both connected
    leds[0] = CRGB(255, 255, 255);
  } else if (wifiConnected && !mqttConnected) {
    // Amber: WiFi connected but MQTT not connected
    leds[0] = CRGB(255, 191, 0);  // Amber color
  } else {
    // Red: Not connected to WiFi or MQTT
    leds[0] = CRGB(255, 0, 0);
  }
  
  FastLED.show();
}

void playChime() {
  Serial.println("Starting chime sequence...");
  
  // Save current LED state
  CRGB savedColor = leds[0];
  
  // Ensure speaker is enabled and set volume
  M5.Speaker.setVolume(speakerVolume);
  
  // Complex doorbell chime pattern: Musical Ding-Dong-Ding-Dong
  // Using musical notes: C5, E5, G5 (C major chord) for "Ding"
  // And C4, E4, G4 (lower C major chord) for "Dong"
  
  // First "Ding" sequence - higher chord (C5, E5, G5)
  int ding1_freq = 523;  // C5
  int ding2_freq = 659;  // E5
  int ding3_freq = 784;  // G5
  int ding_note_duration = 150;  // ms per note
  int ding_pause = 50;  // ms between notes
  
  // Second "Dong" sequence - lower chord (C4, E4, G4)
  int dong1_freq = 262;  // C4
  int dong2_freq = 330;  // E4
  int dong3_freq = 392;  // G4
  int dong_note_duration = 200;  // ms per note
  int dong_pause = 60;  // ms between notes
  
  // Flash LED blue for the entire chime
  leds[0] = CRGB(0, 0, 255);  // Blue
  FastLED.show();
  
  // First "Ding" - play three notes in quick succession (arpeggio)
  Serial.println("Playing Ding (high chord)...");
  M5.Speaker.tone(ding1_freq, ding_note_duration);
  delay(ding_note_duration);
  delay(ding_pause);
  
  M5.Speaker.tone(ding2_freq, ding_note_duration);
  delay(ding_note_duration);
  delay(ding_pause);
  
  M5.Speaker.tone(ding3_freq, ding_note_duration);
  delay(ding_note_duration);
  
  // Pause between Ding and Dong
  delay(200);
  
  // First "Dong" - play three lower notes
  Serial.println("Playing Dong (low chord)...");
  M5.Speaker.tone(dong1_freq, dong_note_duration);
  delay(dong_note_duration);
  delay(dong_pause);
  
  M5.Speaker.tone(dong2_freq, dong_note_duration);
  delay(dong_note_duration);
  delay(dong_pause);
  
  M5.Speaker.tone(dong3_freq, dong_note_duration);
  delay(dong_note_duration);
  
  // Restore LED to previous status color
  leds[0] = savedColor;
  FastLED.show();
  
  Serial.println("Chime sequence complete");
}

void connectWiFi() {
  Serial.printf("Connecting to WiFi: %s\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  
  if (WIFI_ENTERPRISE_ENABLED) {
    // WPA2 Enterprise (PEAP with MSCHAPV2)
    Serial.println("Using WPA2 Enterprise (PEAP/MSCHAPV2)");
    Serial.printf("SSID: %s\n", WIFI_SSID);
    Serial.printf("Username: %s\n", WIFI_ENTERPRISE_USERNAME);
    
    // Disconnect and clear any previous WiFi config
    WiFi.disconnect(true);
    delay(100);
    
    // Set WiFi mode to station
    WiFi.mode(WIFI_STA);
    
    // Configure WPA2 Enterprise using ESP-IDF WPA2 API
    // Set identity (usually same as username for PEAP)
    esp_wifi_sta_wpa2_ent_set_identity((uint8_t*)WIFI_ENTERPRISE_USERNAME, strlen(WIFI_ENTERPRISE_USERNAME));
    
    // Set username and password for PEAP/MSCHAPV2
    esp_wifi_sta_wpa2_ent_set_username((uint8_t*)WIFI_ENTERPRISE_USERNAME, strlen(WIFI_ENTERPRISE_USERNAME));
    esp_wifi_sta_wpa2_ent_set_password((uint8_t*)WIFI_ENTERPRISE_PASSWORD, strlen(WIFI_ENTERPRISE_PASSWORD));
    
    // Trust certificate on first use - don't set CA cert (NULL means trust on first use)
    // This allows connection even if the certificate isn't pre-verified
    esp_wifi_sta_wpa2_ent_set_ca_cert(NULL, 0);
    
    // Enable enterprise mode (PEAP/MSCHAPV2 is the default)
    // Note: The enable function doesn't require a config parameter in this API version
    esp_wifi_sta_wpa2_ent_enable();
    
    // Begin connection with SSID only (credentials already set above)
    WiFi.begin(WIFI_SSID);
  } else {
    // Regular WPA2/WPA3
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }

  int attempts = 0;
  int baseDelay = 500;  // Base delay in milliseconds
  int maxDelay = 5000;   // Maximum delay in milliseconds
  
  while (WiFi.status() != WL_CONNECTED && attempts < 10) {
    // Exponential backoff: delay increases with each attempt
    // Formula: min(baseDelay * 2^attempt, maxDelay)
    int currentDelay = min(baseDelay * (1 << min(attempts, 3)), maxDelay);
    delay(currentDelay);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWiFi connected! IP: %s\n", WiFi.localIP().toString().c_str());
    updateLEDStatus();  // Update LED status after WiFi connection
  } else {
    Serial.println("\nWiFi connection failed!");
    Serial.println("Waiting 30 seconds before resetting...");
    updateLEDStatus();  // Update LED to red
    
    // Wait 30 seconds with LED flashing to indicate reset countdown
    for (int i = 0; i < 30; i++) {
      leds[0] = CRGB(255, 0, 0);  // Red
      FastLED.show();
      delay(500);
      leds[0] = CRGB(0, 0, 0);  // Off
      FastLED.show();
      delay(500);
    }
    
    Serial.println("Resetting controller...");
    delay(1000);
    ESP.restart();  // Reset the ESP32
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
    updateLEDStatus();  // Update LED to white (both connected)
  } else {
    Serial.println("\nAWS IoT connection failed!");
    Serial.printf("Error code: %d\n", client.lastError());
    Serial.println("Common issues:");
    Serial.println("1. Private key format - ensure it's BEGIN RSA PRIVATE KEY");
    Serial.println("2. Certificate mismatch - ensure cert matches the private key");
    Serial.println("3. Network connectivity - check WiFi connection");
    Serial.println("4. AWS IoT endpoint - verify the endpoint is correct");
    updateLEDStatus();  // Update LED to amber (WiFi connected but MQTT not)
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

  // Initialize RGB LED
  FastLED.addLeds<SK6812, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(50);  // Set brightness (0-255)
  leds[0] = CRGB(255, 0, 0);  // Start with red (not connected)
  FastLED.show();
  Serial.println("RGB LED initialized on pin G27");

  // Initialize M5Stack (for speaker only)
  auto cfg = M5.config();
  M5.begin(cfg);
  
  // Initialize and test speaker
  Serial.println("Initializing speaker...");
  auto spk_cfg = M5.Speaker.config();
  spk_cfg.magnification = 32;
  M5.Speaker.config(spk_cfg);

  M5.Speaker.begin();
  M5.Speaker.setVolume(100);
  Serial.printf("Speaker initialized with volume: %d\n", speakerVolume);
  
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

  // Update LED status periodically
  static unsigned long lastLEDUpdate = 0;
  if (millis() - lastLEDUpdate > 500) {  // Update every 500ms
    updateLEDStatus();
    lastLEDUpdate = millis();
  }

  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected! Reconnecting...");
    updateLEDStatus();  // Update to red
    connectWiFi();
    connectAWS();
  }

  // Check MQTT connection
  if (!client.connected()) {
    Serial.println("MQTT disconnected! Reconnecting...");
    updateLEDStatus();  // Update to amber (WiFi connected but MQTT not)
    connectAWS();
  }
}
