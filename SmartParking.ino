/*
  Project: IoT Smart Parking Management System
  Board: ESP32
  Description: This code manages a two-slot parking system using IR sensors for entry/exit,
               ultrasonic sensors for space occupancy, and servo motors for gates.
               It integrates with the Blynk IoT platform for remote monitoring and control.
               OTA (Over-the-Air) updates are enabled for seamless code deployment.
  
  NOTE: This version uses Blynk.logEvent() for notifications, which is compatible with the new Blynk IoT platform.
        You MUST create corresponding events in your Blynk web dashboard for notifications to work.
        Event Codes to create: "vehicle_entry", "parking_full", "vehicle_exit".
*/
#define BLYNK_TEMPLATE_ID "TMPL6sp3rEXK_"
#define BLYNK_TEMPLATE_NAME "Quickstart Template"
#define BLYNK_AUTH_TOKEN "GlDGv6fWTpWQug7DXZBe3-CSUUCO1pG_"
// -------------------
// Library Inclusions
// -------------------
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>
#include <ArduinoOTA.h>

// -------------------
// Blynk Configuration
// -------------------
// You should get Auth Token in the Blynk App.
// Go to the Project Settings (nut icon).
// Set password to "" for open networks.
char ssid[] = "tofa19";
char pass[] = "12345678";

// -------------------
// Pin Definitions
// -------------------
// IR Sensors
const int entryIrPin = 2; // GPIO2 for entry IR sensor
const int exitIrPin = 4;  // GPIO4 for exit IR sensor

// Servo Motors
const int entryServoPin = 15; // GPIO15 for entry gate servo
const int exitServoPin = 13;  // GPIO13 for exit gate servo

// Ultrasonic Sensors
// Slot 1
const int trigPin1 = 5;  // GPIO5 for ultrasonic sensor 1 trigger
const int echoPin1 = 18; // GPIO18 for ultrasonic sensor 1 echo
// Slot 2
const int trigPin2 = 19; // GPIO19 for ultrasonic sensor 2 trigger
const int echoPin2 = 21; // GPIO21 for ultrasonic sensor 2 echo

// -------------------
// Global Variables
// -------------------
Servo entryServo;
Servo exitServo;

int totalSlots = 2;
int occupiedSlots = 0;

// Gate positions
const int gateOpenAngle = 90;
const int gateClosedAngle = 0;

// Threshold distance for ultrasonic sensor to consider a slot occupied (in cm)
const int occupiedDistanceThreshold = 15;

BlynkTimer timer;

// -------------------
// Setup Function
// -------------------
void setup() {
  Serial.begin(115200);
  Serial.println("Booting Smart Parking System...");

  // Initialize components
  pinMode(entryIrPin, INPUT_PULLUP);
  pinMode(exitIrPin, INPUT_PULLUP);
  pinMode(trigPin1, OUTPUT);
  pinMode(echoPin1, INPUT);
  pinMode(trigPin2, OUTPUT);
  pinMode(echoPin2, INPUT);

  // Allow allocation of all timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  entryServo.setPeriodHertz(50); // Standard servo frequency
  entryServo.attach(entryServoPin, 500, 2400); // Attach servo on GPIO15, standard pulse width
  exitServo.setPeriodHertz(50);
  exitServo.attach(exitServoPin, 500, 2400); // Attach servo on GPIO13, standard pulse width

  // Initial gate state
  entryServo.write(gateClosedAngle);
  exitServo.write(gateClosedAngle);

  // Connect to WiFi and Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Setup OTA
  setupOTA();

  // Setup a timer to run checkParkingStatus function every 2 seconds
  timer.setInterval(2000L, checkParkingStatus);
}

// -------------------
// Main Loop
// -------------------
void loop() {
  Blynk.run();
  timer.run();
  ArduinoOTA.handle(); // Handle OTA updates
  handleVehicleEntry();
  handleVehicleExit();
}

// -------------------
// Core Functions
// -------------------

void setupOTA() {
  ArduinoOTA.setHostname("esp32-smart-parking");
  ArduinoOTA
    .onStart([]() {
      String type;
      if (ArduinoOTA.getCommand() == U_FLASH)
        type = "sketch";
      else // U_SPIFFS
        type = "filesystem";
      Serial.println("Start updating " + type);
    })
    .onEnd([]() {
      Serial.println("\nEnd");
    })
    .onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
    })
    .onError([](ota_error_t error) {
      Serial.printf("Error[%u]: ", error);
      if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
      else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
      else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
      else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
      else if (error == OTA_END_ERROR) Serial.println("End Failed");
    });
  ArduinoOTA.begin();
  Serial.println("OTA Initialized");
}


// Function to check parking space status and update Blynk
void checkParkingStatus() {
  int occupiedCount = 0;

  // Check Slot 1
  if (getUltrasonicDistance(trigPin1, echoPin1) < occupiedDistanceThreshold) {
    Blynk.virtualWrite(V5, "Occupied"); // Slot 1 Status
    Blynk.setProperty(V5, "color", "#D32F2F"); // Red
    occupiedCount++;
  } else {
    Blynk.virtualWrite(V5, "Available");
    Blynk.setProperty(V5, "color", "#388E3C"); // Green
  }

  // Check Slot 2
  if (getUltrasonicDistance(trigPin2, echoPin2) < occupiedDistanceThreshold) {
    Blynk.virtualWrite(V6, "Occupied"); // Slot 2 Status
    Blynk.setProperty(V6, "color", "#D32F2F"); // Red
    occupiedCount++;
  } else {
    Blynk.virtualWrite(V6, "Available");
    Blynk.setProperty(V6, "color", "#388E3C"); // Green
  }

  occupiedSlots = occupiedCount;
  int availableSlots = totalSlots - occupiedSlots;

  // Update Blynk dashboard
  Blynk.virtualWrite(V0, availableSlots); // Available slots count
}

// Function to measure distance from ultrasonic sensor
long getUltrasonicDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH);
  // Calculate the distance (in cm)
  return duration * 0.034 / 2;
}

// Function to handle vehicle entry
void handleVehicleEntry() {
  // IR sensor is LOW when an object is detected
  if (digitalRead(entryIrPin) == LOW) {
    if (totalSlots - occupiedSlots > 0) {
      Serial.println("Vehicle detected at entry. Opening gate.");
      entryServo.write(gateOpenAngle);
      Blynk.virtualWrite(V1, 1); // Update entry gate button state in Blynk
      // Use logEvent for notifications in new Blynk platform
      Blynk.logEvent("vehicle_entry", "A vehicle is entering the parking lot.");
      delay(5000); // Wait for the car to pass
      entryServo.write(gateClosedAngle);
      Blynk.virtualWrite(V1, 0);
      Serial.println("Entry gate closed.");
    } else {
      Serial.println("Parking is full. Entry denied.");
      // Use logEvent for notifications in new Blynk platform
      Blynk.logEvent("parking_full", "Parking is full. Entry denied.");
      delay(2000); // Wait before checking again
    }
  }
}

// Function to handle vehicle exit
void handleVehicleExit() {
  if (digitalRead(exitIrPin) == LOW) {
    Serial.println("Vehicle detected at exit. Opening gate.");
    exitServo.write(gateOpenAngle);
    Blynk.virtualWrite(V2, 1); // Update exit gate button state in Blynk
    // Use logEvent for notifications in new Blynk platform
    Blynk.logEvent("vehicle_exit", "A vehicle is exiting the parking lot.");
    delay(5000); // Wait for the car to pass
    exitServo.write(gateClosedAngle);
    Blynk.virtualWrite(V2, 0);
    Serial.println("Exit gate closed.");
  }
}

// -------------------
// Blynk Virtual Pin Handlers
// -------------------

// Manual control for Entry Gate
BLYNK_WRITE(V1) {
  int pinValue = param.asInt();
  if (pinValue == 1) {
    entryServo.write(gateOpenAngle);
    Serial.println("Manual override: Entry gate opened.");
  } else {
    entryServo.write(gateClosedAngle);
    Serial.println("Manual override: Entry gate closed.");
  }
}

// Manual control for Exit Gate
BLYNK_WRITE(V2) {
  int pinValue = param.asInt();
  if (pinValue == 1) {
    exitServo.write(gateOpenAngle);
    Serial.println("Manual override: Exit gate opened.");
  } else {
    exitServo.write(gateClosedAngle);
    Serial.println("Manual override: Exit gate closed.");
  }
}

// Blynk connected handler
BLYNK_CONNECTED() {
  Serial.println("Connected to Blynk!");
  // Sync the virtual pins with the server
  Blynk.syncAll();
}
