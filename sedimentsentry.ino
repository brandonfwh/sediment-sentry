#include <SPI.h>
#include <SD.h>
#include <TinyGPS++.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include "SSD1306Ascii.h"
#include "SSD1306AsciiWire.h"

// --- PINS ---
const int chipSelect = 10;
const int RXPin = 3, TXPin = 2;
const int sensorPin = A0;

// --- CALIBRATION ---
float cleanBaseline = 3.59;
float warningLevel = 3.00;
float dangerLevel = 2.00;

// --- DEMO SETTINGS ---
unsigned long bootTime = 0;
bool demoMode = false;

// --- OBJECTS ---
SSD1306AsciiWire display;
TinyGPSPlus gps;
SoftwareSerial gpsSerial(RXPin, TXPin);
File dataFile;

void setup() {
  Serial.begin(9600);
  gpsSerial.begin(9600);
  delay(500); // Safety delay
  Wire.begin();

  display.begin(&Adafruit128x64, 0x3C);
  display.setFont(System5x7);
  display.clear();
  display.println(F("BOOT SYSTEM...")); 

  display.println(F("SD CARD CHECK..."));
  if (!SD.begin(chipSelect)) {
    display.println(F("SD: MISSING"));
  } else {
    display.println(F("SD: READY"));
    if (!SD.exists("LOG.CSV")) {
      dataFile = SD.open("LOG.CSV", FILE_WRITE);
      if (dataFile) {
        dataFile.println(F("LAT,LON,VOLTAGE,STATUS"));
        dataFile.close();
      }
    }
  }
  bootTime = millis();
  delay(1000);
}

void loop() {
  int rawValue = analogRead(sensorPin);
  float voltage = rawValue * (5.0 / 1024.0);
  unsigned long start = millis();
  while (millis() - start < 200) {
    while (gpsSerial.available() > 0) {
      gps.encode(gpsSerial.read());
    }
  }

  double lat = gps.location.lat();
  double lon = gps.location.lng();
  
  // demo mode
  if (lat == 0.0) {
    if (millis() - bootTime > 10000) {
       demoMode = true;
       lat = 34.0522 + (millis() % 1000) / 100000.0;
       lon = -118.2437 + (millis() % 1000) / 100000.0;
    }
  } else {
    demoMode = false;
  }
  
  const char* statusText;
  if (voltage > warningLevel) statusText = "CLEAN";
  else if (voltage > dangerLevel) statusText = "WARNING";
  else statusText = "DANGER";

  if (lat != 0.0) {
    dataFile = SD.open("LOG.CSV", FILE_WRITE);
    if (dataFile) {
      dataFile.print(lat, 6); dataFile.print(F(","));
      dataFile.print(lon, 6); dataFile.print(F(","));
      dataFile.print(voltage); dataFile.print(F(","));
      dataFile.println(statusText);
      dataFile.close();
    }
  }

  display.setCursor(0, 0);
  display.println(F("SEDIMENT-SENTRY"));
  
  display.print(F("V: ")); display.print(voltage); display.println(F(" V")); 
  
  display.print(F("GPS: "));
  if (lat == 0.0 && !demoMode) {
    display.println(F("SEARCHING..."));
  } else {
    display.print(F("LOCKED")); 
    if (demoMode) display.println(F(" (SIM)"));
    else display.println(F(" (SAT)"));
  }

  display.println(); 
  display.set2X(); 
  display.print(statusText);
  display.set1X(); 
}
