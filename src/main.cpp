#include <WiFi.h>
#include <SinricPro.h>
#include <SinricProSwitch.h>

// ---------------- WIFI -----------------
#define WIFI_SSID "YOUR_WIFI"
#define WIFI_PASS "YOUR_PASS"

// ------------- SINRIC PRO -------------
#define APP_KEY "YOUR_APP_KEY"
#define APP_SECRET "YOUR_APP_SECRET"

// DEVICE IDs
#define HEAD_UP_DEVICE   "HEAD_UP_ID"
#define HEAD_DOWN_DEVICE "HEAD_DOWN_ID"
#define FOOT_UP_DEVICE   "FOOT_UP_ID"
#define FOOT_DOWN_DEVICE "FOOT_DOWN_ID"
#define STOP_DEVICE      "STOP_DEVICE_ID"

// ----------- MOTOR PINS ----------------
#define HEAD_UP_PIN    25
#define HEAD_DOWN_PIN  26
#define FOOT_UP_PIN    27
#define FOOT_DOWN_PIN  14

// Optional: Status LED to show WiFi/activity
#define STATUS_LED     2  // Built-in LED on most ESP32 boards

// ----------- TIMING CONSTANTS ----------
const unsigned long MAX_MOVE_TIME = 6000;      // Auto stop after 6s
const unsigned long DEBOUNCE_TIME = 300;       // Prevent rapid re-triggering
const unsigned long WIFI_TIMEOUT = 20000;      // 20 second WiFi connection timeout

// ----------- STATE VARIABLES -----------
unsigned long movementStart = 0;
unsigned long lastCommand = 0;
bool moving = false;
String activeDeviceId = "";


void stopAll() {
  digitalWrite(HEAD_UP_PIN, LOW);
  digitalWrite(HEAD_DOWN_PIN, LOW);
  digitalWrite(FOOT_UP_PIN, LOW);
  digitalWrite(FOOT_DOWN_PIN, LOW);
  moving = false;

  activeDeviceId = "";
}


void activateMotor(int pin, const String &deviceId) {
  stopAll();  // Safety: ensure no other motors are running
  digitalWrite(pin, HIGH);
  moving = true;
  movementStart = millis();
  activeDeviceId = deviceId;
}


bool onPowerState(const String &deviceId, bool &state) {
  
  // Debouncing: prevent rapid re-triggering
  if(millis() - lastCommand < DEBOUNCE_TIME) {
    return true;
  }
  lastCommand = millis();
  
  // If turning off, stop all motors
  if(state == false) {
    stopAll();
    return true;
  }
  
  // ---------- HEAD ----------
  if(deviceId == HEAD_UP_DEVICE) {
    activateMotor(HEAD_UP_PIN, deviceId);
  }
  else if(deviceId == HEAD_DOWN_DEVICE) {
    activateMotor(HEAD_DOWN_PIN, deviceId);
  }
  
  // ---------- FOOT ----------
  else if(deviceId == FOOT_UP_DEVICE) {
    activateMotor(FOOT_UP_PIN, deviceId);
  }
  else if(deviceId == FOOT_DOWN_DEVICE) {
    activateMotor(FOOT_DOWN_PIN, deviceId);
  }
  
  // ---------- STOP ----------
  else if(deviceId == STOP_DEVICE) {
    stopAll();
  }
  
  return true;
}


void setupWiFi() {
  Serial.println("Connecting to WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  
  unsigned long startAttempt = millis();
  
  while(WiFi.status() != WL_CONNECTED && 
        millis() - startAttempt < WIFI_TIMEOUT) {
    delay(500);
    Serial.print(".");
    // Blink LED while connecting
    digitalWrite(STATUS_LED, !digitalRead(STATUS_LED));
  }
  
  if(WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    digitalWrite(STATUS_LED, HIGH);  // Solid on when connected
  } else {
    Serial.println("\nWiFi Connection Failed!");
    digitalWrite(STATUS_LED, LOW);
    // Optional: could retry or enter safe mode
  }
}


void setup() {
  
  // Initialize Serial for debugging
  Serial.begin(115200);
  Serial.println("\n\nESP32 Bed Controller Starting...");
  
  // Initialize pins
  pinMode(HEAD_UP_PIN, OUTPUT);
  pinMode(HEAD_DOWN_PIN, OUTPUT);
  pinMode(FOOT_UP_PIN, OUTPUT);
  pinMode(FOOT_DOWN_PIN, OUTPUT);
  pinMode(STATUS_LED, OUTPUT);
  
  stopAll();  // Ensure all motors start in OFF state
  
  // Connect to WiFi
  setupWiFi();
  
  // Initialize SinricPro devices
  SinricProSwitch &HeadUp = SinricPro[HEAD_UP_DEVICE];
  HeadUp.onPowerState(onPowerState);
  
  SinricProSwitch &HeadDown = SinricPro[HEAD_DOWN_DEVICE];
  HeadDown.onPowerState(onPowerState);
  
  SinricProSwitch &FootUp = SinricPro[FOOT_UP_DEVICE];
  FootUp.onPowerState(onPowerState);
  
  SinricProSwitch &FootDown = SinricPro[FOOT_DOWN_DEVICE];
  FootDown.onPowerState(onPowerState);
  
  SinricProSwitch &StopSwitch = SinricPro[STOP_DEVICE];
  StopSwitch.onPowerState(onPowerState);
  
  // Start SinricPro
  SinricPro.begin(APP_KEY, APP_SECRET);
  
  Serial.println("Setup Complete!");
}

void loop() {
  
  // Handle SinricPro communication
  SinricPro.handle();
  
  // Auto-stop after MAX_MOVE_TIME
  if(moving && millis() - movementStart > MAX_MOVE_TIME) {
    Serial.println("Auto-stop: Max movement time reached");
    stopAll();
  }
  
  // WiFi reconnection logic
  if(WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected! Attempting reconnection...");
    digitalWrite(STATUS_LED, LOW);
    stopAll();  // Safety: stop motors if WiFi drops
    setupWiFi();
  }
}