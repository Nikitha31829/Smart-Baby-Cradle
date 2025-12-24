// DFPlayer Mini Includes
#include "DFRobotDFPlayerMini.h"

// Blynk Includes
#define BLYNK_TEMPLATE_ID "TMPL308u3t73y"
#define BLYNK_TEMPLATE_NAME "Smart Baby Cradle"
#define BLYNK_AUTH_TOKEN "W0y3Qg1uGxa_6tLv0E6pH4uNnVy1-ICF"
#include <BlynkSimpleEsp32.h>
#include <WiFi.h>
#include <ESP32Servo.h>

// Wi-Fi Credentials
const char* ssid = "nikitha";
const char* pass = "nikitha";

// Pin Definitions
const int servoPin = 18;            // Servo motor
const int soundSensorPin = 34;      // Sound sensor
const int raindropSensorPin = 32;   // Raindrop sensor
const int ledPin = LED_BUILTIN;     // Built-in LED

// Servo and DFPlayer Objects
Servo myServo;
HardwareSerial mySerial(2);         // Serial2 for ESP32
DFRobotDFPlayerMini myDFPlayer;

// Variables
bool cradleOn = false;
unsigned long previousMillis = 0;
const long interval = 1000;         // Time between servo movements (1 second)
const long debounceDelay = 500;    // Debounce delay for sound detection
bool movingForward = true;
unsigned long lastCryDetectedTime = 0;

void setup() {
  // Serial for debugging
  Serial.begin(115200);

  // Initialize DFPlayer Mini
  mySerial.begin(9600, SERIAL_8N1, 16, 17);  // RX=16, TX=17 for DFPlayer Mini
  if (!myDFPlayer.begin(mySerial)) {
    Serial.println("DFPlayer Mini initialization failed! Check connections and SD card.");
    while (true);
  }
  myDFPlayer.volume(30);  // Set volume (0-30)
  Serial.println("DFPlayer Mini initialized successfully!");

  // Blynk and Wi-Fi setup
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Servo setup
  myServo.attach(servoPin);
  myServo.write(0);  // Start at 0 degrees

  // Sensor and LED setup
  pinMode(soundSensorPin, INPUT);
  pinMode(raindropSensorPin, INPUT);
  pinMode(ledPin, OUTPUT);
}

void loop() {
  Blynk.run();

  unsigned long currentMillis = millis();

  // Cry detection with debounce
  int cryDetected = digitalRead(soundSensorPin);
  if (cryDetected == HIGH && (currentMillis - lastCryDetectedTime) > debounceDelay) {
    Serial.println("Cry detected!");

    // Turn on cradle and play song
    cradleOn = true;
    myDFPlayer.play(1);  // Play the first file (0001.mp3)
    Serial.println("Playing lullaby...");

    lastCryDetectedTime = currentMillis;
    digitalWrite(ledPin, HIGH);  // Indicate cradle is active
    Blynk.virtualWrite(V2, 1);  // Update Blynk virtual pin
  }

  // Wetness detection
  int wetDetected = digitalRead(raindropSensorPin);
  if (wetDetected == LOW) {  // Assuming LOW indicates wetness
    Serial.println("Wetness detected! Cradle stopped.");

    cradleOn = false;        // Stop cradle
    myServo.write(0);        // Stop swinging
    myDFPlayer.stop();       // Stop playback
    digitalWrite(ledPin, LOW);
    Blynk.virtualWrite(V3, 0);  // Update Blynk virtual pin
  } else {
    Blynk.virtualWrite(V3, 1);  // Update Blynk virtual pin
  }

  // Cradle movement (servo)
  if (cradleOn) {
    if (currentMillis - previousMillis >= interval) {
      previousMillis = currentMillis;

      // Swing the cradle
      if (movingForward) {
        myServo.write(90);  // Move to 90 degrees
        movingForward = false;
      } else {
        myServo.write(0);   // Move back to 0 degrees
        movingForward = true;
      }
      Serial.println("Servo moved");
    }
  }
}

// Manual control via Blynk App
BLYNK_WRITE(V1) {
  int pinValue = param.asInt();
  if (pinValue == 1) {
    cradleOn = true;
    myDFPlayer.play(1);  // Play the first file (0001.mp3)
    Serial.println("Cradle ON and playing lullaby");
  } else {
    cradleOn = false;
    myServo.write(0);    // Stop swinging
    myDFPlayer.stop();   // Stop playback
    Serial.println("Cradle OFF");
  }
}
