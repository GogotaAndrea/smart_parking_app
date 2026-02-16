#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

// LCD configuration
int lcdAddress = 0x27;
int lcdCols = 16;
int lcdRows = 2;
LiquidCrystal_I2C lcd(lcdAddress, lcdCols, lcdRows);

// Servo configuration
Servo entryGate;
Servo exitGate;
int entryGatePin = D5;
int exitGatePin  = D6;

// IR sensor pins
int entrySensorPin = D3;
int exitSensorPin  = D4;

// Variables
bool carDetectedEntry = false;
bool carDetectedExit = false;
bool entryOpen = false;
bool exitOpen = false;
int totalParkingSpots = 20;
int availableSpots = 19;

// WiFi / ThingSpeak
const char* ssid = "TP-LINK 7788";
const char* password = "*****";
String apiKey = "PVE7GAL5OGKP4LHL"; // Write API Key ThingSpeak
String server = "http://api.thingspeak.com/update";
WiFiClient client;

void setup() {
  Serial.begin(115200);

  // LCD init
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Parking:");

  // Servo init
  entryGate.attach(entryGatePin);
  exitGate.attach(exitGatePin);
  closeEntryGate();
  closeExitGate();

  // IR sensors
  pinMode(entrySensorPin, INPUT);
  pinMode(exitSensorPin, INPUT);

  // WiFi connection (non-blocking cu timeout)
  WiFi.begin(ssid, password);
  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
    delay(100); // doar 100ms
  }
  if(WiFi.status() == WL_CONNECTED){
    Serial.println("WiFi connected");
  } else {
    Serial.println("WiFi NOT connected");
  }
}

void loop() {
  // Check if parking is full
  if (availableSpots <= 0) {
    lcd.setCursor(0, 1);
    lcd.print("Sorry,is full");
    delay(100);
    // Check for a car at the exit gate
    carDetectedExit = digitalRead(exitSensorPin) == HIGH;
    if (carDetectedExit && !exitOpen) {
      exitOpen = true;
      openExitGate();
      availableSpots++;
      sendToServer(availableSpots); // Trimite la ThingSpeak
      updateLCD();
      delay(2000);
    } else if (!carDetectedExit && exitOpen) {
      exitOpen = false;
      closeExitGate();
    }
  } else
  {
    // Check for a car at the entry gate
    carDetectedEntry = digitalRead(entrySensorPin) == HIGH;
    if (carDetectedEntry && !entryOpen) {
      entryOpen = true;
      openEntryGate();
      availableSpots--;
      sendToServer(availableSpots); // Trimite la ThingSpeak
      updateLCD();
      delay(2000);
    } else if (!carDetectedEntry && entryOpen) {
      entryOpen = false;
      closeEntryGate();
    }
    // Check for a car at the exit gate
    carDetectedExit = digitalRead(exitSensorPin) == HIGH;
    if (carDetectedExit && !exitOpen) {
      exitOpen = true;
      openExitGate();
      availableSpots++;
      sendToServer(availableSpots); // Trimite la ThingSpeak
      updateLCD();
      delay(2000);
    } else if (!carDetectedExit && exitOpen) {
      exitOpen = false;
      closeExitGate();
    }
  }
  delay(2000); // Small delay to stabilize loop
}

void openEntryGate() {
  entryGate.write(180); // Change angles as needed for entry gate
}

void closeEntryGate() {
  entryGate.write(0); // Change angles as needed for entry gate
}

void openExitGate() {
  exitGate.write(180); // Change angles as needed for exit gate
  
}

void closeExitGate() {
  exitGate.write(0); // Change angles as needed for exit gate
}

void updateLCD() {
  lcd.setCursor(0, 1);
  lcd.print("Available: " + String(availableSpots) + "/" + String(totalParkingSpots));
}
int lastSentSpots = -1; // Variabilă pentru a evita trimiterea repetată

void sendToServer(int spots) {
  if (WiFi.status() == WL_CONNECTED) {
    if (spots != lastSentSpots) {  // Trimite doar dacă s-a schimbat
      HTTPClient http;
      String url = "http://api.thingspeak.com/update?api_key=" + apiKey + "&field1=" + String(spots);
      http.begin(client, url);
      http.GET();
      http.end();
      lastSentSpots = spots; // memorăm ultima valoare trimisă
      Serial.println("Sent to ThingSpeak: " + String(spots));
    }
  }
}
