

#include <Arduino.h>
#if defined(ESP32)
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif
#include <Firebase_ESP_Client.h>

// Provide the token generation process info.
#include "addons/TokenHelper.h"
// Provide the RTDB payload printing info and other helper functions.
#include "addons/RTDBHelper.h"

// Insert your network credentials
#define WIFI_SSID "Shrooq's Galaxy A52s 5G"
#define WIFI_PASSWORD "sharshaq"

// Insert Firebase project API Key
#define API_KEY "AIzaSyAOMGc3_0LVeaqyGnniWfWyOeZnbqdKZ2w"

// Insert RTDB URL
#define DATABASE_URL "https://iotsmartplantirrigationsystem-default-rtdb.firebaseio.com/"

// Define Firebase Data object
FirebaseData fbdo;

FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;
bool signupOK = false;

#include <DHT11.h>

#define DHT11_PIN D1
DHT11 dht11(DHT11_PIN);

// Constants for Soil Moisture sensor
#define SOIL_MOISTURE_PIN A0 
#define DRY_THRESHOLD 700  

// Constants for Relay
#define RELAY_PIN D7 

void setup() {
  Serial.begin(115200);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());
  Serial.println();

  // Initialize Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("ok");
    signupOK = true;
  } else {
    Serial.printf("%s\n", config.signer.signupError.message.c_str());
  }

  config.token_status_callback = tokenStatusCallback;
  
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // Initialize Relay pin as output
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // Start with the relay off

  // Initialize Soil Moisture sensor pin
  pinMode(SOIL_MOISTURE_PIN, INPUT);
}

void loop() {
  // Variables to hold the temperature and humidity values.
  int temperature = 0;
  int humidity = 0;
  
  // Attempt to read the temperature and humidity values from the DHT11 sensor.
  int result = dht11.readTemperatureHumidity(temperature, humidity);

  // Check the results of the readings.
  if (result == 0) {
    // If the reading is successful, print the temperature and humidity values.
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.print(" °C\tHumidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  } else {
    // Print an error message based on the error code if the reading fails.
    Serial.println(DHT11::getErrorString(result));
  }

  // Read Soil Moisture sensor value
  int soilMoistureValue = analogRead(SOIL_MOISTURE_PIN);
  Serial.print("Soil Moisture Value: ");
  Serial.println(soilMoistureValue);
  
  // Check Soil Moisture level and control the relay
  if (soilMoistureValue > DRY_THRESHOLD) {
    Serial.println("Soil is dry, turning on the water pump.");
    digitalWrite(RELAY_PIN, HIGH); // Turn on the relay (active low)
  } else {
    Serial.println("Soil is moist, turning off the water pump.");
    digitalWrite(RELAY_PIN, LOW); // Turn off the relay
  }

 // Send data to Firebase
  if (Firebase.ready() && signupOK && (millis() - sendDataPrevMillis > 15000 || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();
    
    // Send temperature data to Firebase
    if (Firebase.RTDB.setString(&fbdo, "/IOTSmartPlantMonitoringandIrrigationSystem/Temperature", String(temperature))) {
      Serial.println("Temperature data sent successfully.");
    } else {
      Serial.println("Failed to send temperature data.");
      Serial.println("REASON: " + fbdo.errorReason());
    }

    // Send humidity data to Firebase
    if (Firebase.RTDB.setString(&fbdo, "/IOTSmartPlantMonitoringandIrrigationSystem/Humidity", String(humidity))) {
      Serial.println("Humidity data sent successfully.");
    } else {
      Serial.println("Failed to send humidity data.");
      Serial.println("REASON: " + fbdo.errorReason());
    }

    // Send moisture data to Firebase
    if (Firebase.RTDB.setString(&fbdo, "/IOTSmartPlantMonitoringandIrrigationSystem/Moisture", String(soilMoistureValue))) {
      Serial.println("Moisture data sent successfully.");
    } else {
      Serial.println("Failed to send moisture data.");
      Serial.println("REASON: " + fbdo.errorReason());
    }
    
    
  }
  
  // Wait before the next reading
  delay(1000); // 1 second delay
}
