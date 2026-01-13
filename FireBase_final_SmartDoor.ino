#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <ESP32Servo.h>

// --- 1. CONFIGURATION ---
#define WIFI_SSID       "PRIME"
#define WIFI_PASSWORD   "012345678"

#define API_KEY         "AIzaSyAXyklbySkeFOUc6gS6MntWyz2icImkW4E"
#define DATABASE_URL    "https://smartdoor-f8abe-default-rtdb.asia-southeast1.firebasedatabase.app/"  

// User Credentials (created in Firebase Auth)
#define USER_EMAIL      "admin@test.com"
#define USER_PASSWORD   "123456"

// Hardware Pins
#define TRIG_PIN  16
#define ECHO_PIN  7
#define SERVO_PIN 13

// --- 2. OBJECTS & VARIABLES ---
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
Servo myServo;

unsigned long sendDataPrevMillis = 0;
bool firebaseOpenRequest = false;
int doorState = 0; // 0 = Closed, 1 = Open

void setup() {
  Serial.begin(115200);

  // Servo Setup
  myServo.attach(SERVO_PIN);
  myServo.write(0); // Start closed

  // Sensor Setup
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // WiFi Setup
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nConnected with IP: ");
  Serial.println(WiFi.localIP());

  // Firebase Setup
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  
  // Sign in
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void loop() {
  // --- A. READ DISTANCE ---
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH);
  float distanceCm = duration * 0.034 / 2;

  // --- B. READ FIREBASE (Every 500ms to avoid spamming) ---
  if (Firebase.ready() && (millis() - sendDataPrevMillis > 500 || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();
    
    // Check for a node named "door_remote" in Firebase
    // If it is TRUE, we force the door open
    if (Firebase.RTDB.getBool(&fbdo, "/door_remote")) {
      if (fbdo.dataType() == "boolean") {
        firebaseOpenRequest = fbdo.boolData();
        Serial.print("Firebase Remote Request: ");
        Serial.println(firebaseOpenRequest);
      }
    }
  }

  // --- C. LOGIC CONTROLLER ---
  // Open if: Person is close (< 20cm) OR Firebase says Open
  if (distanceCm < 20 && distanceCm > 0 || firebaseOpenRequest == true) {
    if (doorState == 0) {
      Serial.println("Opening Door...");
      myServo.write(90); // Rotate to 90 degrees
      doorState = 1;
      delay(1000); // Wait for servo to move
    }
  } 
  else {
    if (doorState == 1) {
      Serial.println("Closing Door...");
      myServo.write(0); // Rotate back to 0
      doorState = 0;
      delay(1000);
    }
  }
  
  delay(100);
}