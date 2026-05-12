#define BLYNK_TEMPLATE_ID "TMPL3lizXVzsv"
#define BLYNK_TEMPLATE_NAME "Smart Energy Meter"
#define BLYNK_AUTH_TOKEN "BQDMx9fw5TDSgaZnPAU-l1rNXRDWEMJC"

#define BLYNK_PRINT Serial

// inputs
int volt = 35;
int curr = 34;

#include "EmonLib.h"
#include <EEPROM.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

// WiFi Credentials
char ssid[] = "Hsck_me";
char pass[] = "Sixty@69";

// Calibration Values
const float vCalibration = 41.5;
const float currCalibration = 0.15;

// Energy Monitor Object
EnergyMonitor emon;

// Blynk Timer
BlynkTimer timer;

// Energy Variables
float kWh = 0.0;

unsigned long lastMillis = 0;

//new variables
float previousCurrent = 0;
bool theftDetected = false;

const float currentThreshold = 3.0;     // Max allowed current
const float spikeThreshold = 2.0;       // Sudden spike threshold



// EEPROM Address
const int addrKWh = 0;

// Function Prototypes
void sendEnergyDataToBlynk();
void readEnergyDataFromEEPROM();
void saveEnergyDataToEEPROM();

void setup()
{
  Serial.begin(115200);

  // Connect to Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // EEPROM Start
  EEPROM.begin(32);

  // Read Saved Energy Data
  readEnergyDataFromEEPROM();

  // Initialize Last Time
  lastMillis = millis();

  // Setup Sensors
  emon.voltage(volt, vCalibration, 1.7);
  emon.current(curr, currCalibration);

  // Send Data Every 5 Seconds
  timer.setInterval(5000L, sendEnergyDataToBlynk);

  Serial.println("Smart Energy Meter Started");
}

void loop()
{
  Blynk.run();
  timer.run();
}

void sendEnergyDataToBlynk()
{
  // Calculate Voltage & Current
  emon.calcVI(20, 2000);


// ---------- POWER THEFT DETECTION ----------

// Sudden Spike Detection
float currentDifference = abs(emon.Irms - previousCurrent);

// Send Difference to Blynk
Blynk.virtualWrite(V5, currentDifference);

// Condition 1: Overcurrent
if (emon.Irms > currentThreshold)
{
  theftDetected = true;
  Serial.println("⚠ HIGH CURRENT THEFT DETECTED!");
}

// Condition 2: Sudden Spike
if (currentDifference > spikeThreshold)
{
  theftDetected = true;
  Serial.println("⚠ SUDDEN LOAD SPIKE DETECTED!");
}

// Save current for next comparison
previousCurrent = emon.Irms;


  // Energy Calculation
  unsigned long currentMillis = millis();

  kWh += emon.apparentPower *
         (currentMillis - lastMillis) / 3600000000.0;

  lastMillis = currentMillis;

  // Serial Monitor Output
  Serial.print("Voltage: ");
  Serial.print(emon.Vrms);
  Serial.println(" V");

  Serial.print("Current: ");
  Serial.print(emon.Irms);
  Serial.println(" A");

  Serial.print("Power: ");
  Serial.print(emon.apparentPower);
  Serial.println(" W");

  Serial.print("Energy: ");
  Serial.print(kWh, 5);
  Serial.println(" kWh");

  Serial.println("----------------------");

  // Save Energy Data
  saveEnergyDataToEEPROM();

  // Send Data to Blynk
  Blynk.virtualWrite(V0, emon.Vrms);
  Blynk.virtualWrite(V1, emon.Irms);
  Blynk.virtualWrite(V2, emon.apparentPower);
  Blynk.virtualWrite(V3, kWh);
  Blynk.virtualWrite(V4, theftDetected);
  Blynk.logEvent("theft_alert", "⚠ Power Theft Detected!");
}

void readEnergyDataFromEEPROM()
{
  EEPROM.get(addrKWh, kWh);

  if (isnan(kWh))
  {
    kWh = 0.0;
    saveEnergyDataToEEPROM();
  }
}

void saveEnergyDataToEEPROM()
{
  EEPROM.put(addrKWh, kWh);
  EEPROM.commit();
}
