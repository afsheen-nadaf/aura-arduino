#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <Servo.h>
#include <SoftwareSerial.h>
#include "DFRobotDFPlayerMini.h"
#include "SinricPro.h"
#include "SinricProSwitch.h"

// ---------------- WiFi & Sinric Credentials ----------------
#define WIFI_SSID "Rvu1234"
#define WIFI_PASS "alan1234"

#define APP_KEY "f427ea92-5544-4119-8436-10ca118569d1"
#define APP_SECRET "8e722a84-054e-4a82-b8ec-7a54a5f6cecd-f933d1b6-f9c4-47af-9b6d-8c48d9cf7982"

// ---------------- Device IDs ----------------
#define LED_DEVICE_ID "68e3584e5918d860c0a05779"
#define MAIN_DOOR_DEVICE_ID "69074694fb7ad9267885de54"
#define MUSIC_PLAYER_DEVICE_ID "690789776cf03d7232c26efe"

// ---------------- Pins ----------------
#define LED_PIN 2         // D4
#define MAIN_SERVO_PIN 5  // D1

// WIRING REMINDER:
// NodeMCU D5 (GPIO 14) -> DFPlayer RX
// NodeMCU D6 (GPIO 12) -> DFPlayer TX
#define DFPLAYER_RX 12    // D6 (RX listens to DFPlayer TX)
#define DFPLAYER_TX 14    // D5 (TX talks to DFPlayer RX)

Servo mainDoorServo;
SoftwareSerial mySoftwareSerial(DFPLAYER_RX, DFPLAYER_TX); 
DFRobotDFPlayerMini mp3;

// ---------------- Servo Helper ----------------
void moveServoSmooth(Servo &servo, int startAngle, int endAngle, int stepDelay) {
  if (startAngle < endAngle) {
    for (int pos = startAngle; pos <= endAngle; pos++) {
      servo.write(pos);
      delay(stepDelay);
    }
  } else {
    for (int pos = startAngle; pos >= endAngle; pos--) {
      servo.write(pos);
      delay(stepDelay);
    }
  }
}

// ---------------- SinricPro Callbacks ----------------
bool onLightPowerState(const String &deviceId, bool state) {
  Serial.printf("Device %s turned %s\r\n", deviceId.c_str(), state ? "on" : "off");
  digitalWrite(LED_PIN, state ? HIGH : LOW);
  return true;
}

bool onMainDoorPowerState(const String &deviceId, bool state) {
  Serial.printf("Door turned %s\r\n", state ? "OPEN" : "CLOSE");
  int startAngle = state ? 0 : 180;
  int endAngle = state ? 180 : 0;
  moveServoSmooth(mainDoorServo, startAngle, endAngle, 5);
  return true;
}

bool onMusicPlayerPowerState(const String &deviceId, bool state) {
  Serial.printf("Music Player turned %s\r\n", state ? "ON" : "OFF");
  
  if (state) {
    // CHANGED: Instead of playing song 1, we play the Next song.
    Serial.println("Skipping to next track...");
    mp3.next(); 
  } else {
    // When turned off, we pause.
    mp3.pause();
  }
  return true;
}

// ---------------- Setup ----------------
void setup() {
  // 1. Start Serial & Wait for Hardware to Stabilize
  Serial.begin(115200);
  delay(2000); // CRITICAL DELAY for DFPlayer & Power Bank
  
  pinMode(LED_PIN, OUTPUT);
  mainDoorServo.attach(MAIN_SERVO_PIN);

  // 2. Setup DFPlayer
  mySoftwareSerial.begin(9600);
  
  Serial.println("\nInitializing DFPlayer...");
  // Use "Blind Mode" (false, false) to fix Clone Chip issues
  if (!mp3.begin(mySoftwareSerial, false, false)) {
    Serial.println("DFPlayer Warning: Unable to begin (Check Wiring/SD)!");
  } else {
    Serial.println("DFPlayer Online.");
  }
  
  mp3.volume(25); // Set volume high so you can hear it

  // 3. Connect WiFi
  Serial.print("Connecting to WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // 4. Setup SinricPro
  SinricProSwitch &roomLight = SinricPro[LED_DEVICE_ID];
  roomLight.onPowerState(onLightPowerState);

  SinricProSwitch &mainDoor = SinricPro[MAIN_DOOR_DEVICE_ID];
  mainDoor.onPowerState(onMainDoorPowerState);

  SinricProSwitch &musicPlayer = SinricPro[MUSIC_PLAYER_DEVICE_ID];
  musicPlayer.onPowerState(onMusicPlayerPowerState);

  SinricPro.begin(APP_KEY, APP_SECRET);
  Serial.println("SinricPro Started. Ready for commands.");
}

// ---------------- Loop ----------------
void loop() {
  SinricPro.handle();
}