/*
  SMART ENERGY METER - WOKWI SIMULATION
  Board: Arduino Uno

  IMPORTANT:
  - This is a simulation-only educational model.
  - Two potentiometers substitute for voltage/current sensor outputs.
  - It is NOT a calibrated energy meter and must NOT be connected to mains.
  - Voltage/current/power are simulated values, not real measurements.

  Features:
  - Simulated voltage and current inputs on A0 and A1
  - Voltage, current, estimated real power, energy and cost calculations
  - SSD1306 I2C OLED display
  - CSV logging to a simulated microSD card
  - Button interrupt for manual log request
  - Serial commands: HELP, STATUS, LOG, SHOW, INTERVAL n,
    TARIFF x, RESET
*/

#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <stdlib.h>
#include <string.h>


// ---------------- PIN CONFIGURATION ----------------
const uint8_t VOLTAGE_PIN = A0;  // Potentiometer simulates voltage sensor
const uint8_t CURRENT_PIN = A1;  // Potentiometer simulates current sensor
const uint8_t BUTTON_PIN  = 2;   // Interrupt-capable pin on Uno
const uint8_t SD_CS_PIN   = 10;

// ---------------- DISPLAY CONFIGURATION --------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------------- ENERGY MODEL ------------------------
// Potentiometer ranges are mapped to educational example ranges.
const float MIN_VOLTAGE = 180.0f;
const float MAX_VOLTAGE = 260.0f;
const float MAX_CURRENT = 10.0f;
const float POWER_FACTOR = 0.90f;  // Fixed assumption for the simulation

// Example tariff only. Change it with the TARIFF command.
float tariffPerKWh = 8.0f;

const unsigned long MEASURE_INTERVAL_MS = 250UL;
unsigned long loggingIntervalMs = 5000UL;
unsigned long lastMeasureMs = 0;
unsigned long lastLogMs = 0;
unsigned long lastButtonAcceptedMs = 0;

float voltageV = 230.0f;
float currentA = 0.0f;
float powerW = 0.0f;
float energyKWh = 0.0f;
float estimatedCost = 0.0f;
int voltageRaw = 0;
int currentRaw = 0;
unsigned long recordsThisRun = 0;
bool sdReady = false;
bool oledReady = false;

volatile bool buttonEvent = false;
const char LOG_FILE[] = "energy.csv";
const uint8_t SERIAL_BUFFER_SIZE = 80;

// Interrupt service routine: only sets a flag.
void onButtonInterrupt() {
  buttonEvent = true;
}

float mapFloat(int value, int inMin, int inMax, float outMin, float outMax) {
  return outMin + (float)(value - inMin) * (outMax - outMin) /
         (float)(inMax - inMin);
}

bool updateMeasurementsAndEnergy(unsigned long now) {
  unsigned long elapsed = now - lastMeasureMs;
  if (elapsed < MEASURE_INTERVAL_MS) return false;

  // Use actual elapsed time so the energy integration remains time-based.
  lastMeasureMs = now;
  voltageRaw = analogRead(VOLTAGE_PIN);
  currentRaw = analogRead(CURRENT_PIN);

  voltageV = mapFloat(voltageRaw, 0, 1023, MIN_VOLTAGE, MAX_VOLTAGE);
  currentA = mapFloat(currentRaw, 0, 1023, 0.0f, MAX_CURRENT);
  powerW = voltageV * currentA * POWER_FACTOR;

  // W * milliseconds / 3,600,000,000 = kWh.
  energyKWh += (powerW * (float)elapsed) / 3600000000.0f;
  estimatedCost = energyKWh * tariffPerKWh;
  return true;
}

void refreshDisplay() {
  if (!oledReady) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("SMART ENERGY METER"));
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setCursor(0, 14);
  display.print(F("Voltage: "));
  display.print(voltageV, 1);
  display.println(F(" V"));

  display.setCursor(0, 25);
  display.print(F("Current: "));
  display.print(currentA, 2);
  display.println(F(" A"));

  display.setCursor(0, 36);
  display.print(F("Power:   "));
  display.print(powerW, 1);
  display.println(F(" W"));

  display.setCursor(0, 47);
  display.print(F("Energy: "));
  display.print(energyKWh, 5);
  display.println(F(" kWh"));

  display.setCursor(0, 56);
  display.print(F("SD:"));
  display.print(sdReady ? F("OK") : F("ERR"));
  display.print(F(" Cost:Rs"));
  display.print(estimatedCost, 2);
  display.display();
}

void appendRecord(const char *trigger) {
  if (!sdReady) {
    Serial.println(F("[ERROR] SD card is not ready; record not saved."));
    return;
  }

  File dataFile = SD.open(LOG_FILE, FILE_WRITE);
  if (!dataFile) {
    Serial.println(F("[ERROR] Could not open energy.csv."));
    return;
  }

  dataFile.print(millis() / 1000UL);
  dataFile.print(',');
  dataFile.print(voltageV, 2);
  dataFile.print(',');
  dataFile.print(currentA, 3);
  dataFile.print(',');
  dataFile.print(powerW, 2);
  dataFile.print(',');
  dataFile.print(energyKWh, 7);
  dataFile.print(',');
  dataFile.print(tariffPerKWh, 2);
  dataFile.print(',');
  dataFile.print(estimatedCost, 4);
  dataFile.print(',');
  dataFile.println(trigger);
  dataFile.close();

  recordsThisRun++;
  Serial.print(F("[SAVED] Energy record appended. Trigger: "));
  Serial.println(trigger);
}

void takeSnapshot(const char *trigger) {
  // The latest sensor values and energy are refreshed before logging.
  unsigned long now = millis();
  voltageRaw = analogRead(VOLTAGE_PIN);
  currentRaw = analogRead(CURRENT_PIN);
  voltageV = mapFloat(voltageRaw, 0, 1023, MIN_VOLTAGE, MAX_VOLTAGE);
  currentA = mapFloat(currentRaw, 0, 1023, 0.0f, MAX_CURRENT);
  powerW = voltageV * currentA * POWER_FACTOR;
  refreshDisplay();

  Serial.println(F("\n--- ENERGY METER READING ---"));
  Serial.print(F("Voltage: ")); Serial.print(voltageV, 2); Serial.println(F(" V"));
  Serial.print(F("Current: ")); Serial.print(currentA, 3); Serial.println(F(" A"));
  Serial.print(F("Estimated real power: ")); Serial.print(powerW, 2); Serial.println(F(" W"));
  Serial.print(F("Accumulated energy: ")); Serial.print(energyKWh, 7); Serial.println(F(" kWh"));
  Serial.print(F("Estimated cost: Rs ")); Serial.println(estimatedCost, 4);
  appendRecord(trigger);
  refreshDisplay();
}

void printHelp() {
  Serial.println(F("\nCommands:"));
  Serial.println(F("HELP         - show commands"));
  Serial.println(F("STATUS       - show current meter values"));
  Serial.println(F("LOG          - save a manual record"));
  Serial.println(F("SHOW         - print energy.csv"));
  Serial.println(F("INTERVAL n   - set automatic log interval in seconds (2-60)"));
  Serial.println(F("TARIFF x     - set example tariff in Rs/kWh (0-1000)"));
  Serial.println(F("RESET        - reset accumulated energy for this run"));
}

void printStatus() {
  Serial.println(F("\n--- METER STATUS ---"));
  Serial.print(F("SD card: ")); Serial.println(sdReady ? F("READY") : F("NOT READY"));
  Serial.print(F("OLED: ")); Serial.println(oledReady ? F("READY") : F("NOT READY"));
  Serial.print(F("Logging interval: ")); Serial.print(loggingIntervalMs / 1000UL); Serial.println(F(" s"));
  Serial.print(F("Voltage: ")); Serial.print(voltageV, 2); Serial.println(F(" V"));
  Serial.print(F("Current: ")); Serial.print(currentA, 3); Serial.println(F(" A"));
  Serial.print(F("Power: ")); Serial.print(powerW, 2); Serial.println(F(" W"));
  Serial.print(F("Energy: ")); Serial.print(energyKWh, 7); Serial.println(F(" kWh"));
  Serial.print(F("Tariff: Rs ")); Serial.print(tariffPerKWh, 2); Serial.println(F("/kWh"));
  Serial.print(F("Estimated cost: Rs ")); Serial.println(estimatedCost, 4);
  Serial.print(F("Records this run: ")); Serial.println(recordsThisRun);
}

void showLogFile() {
  if (!sdReady) {
    Serial.println(F("[ERROR] SD card is not ready."));
    return;
  }
  File dataFile = SD.open(LOG_FILE, FILE_READ);
  if (!dataFile) {
    Serial.println(F("[ERROR] energy.csv could not be opened."));
    return;
  }
  Serial.println(F("\n----- energy.csv START -----"));
  while (dataFile.available()) Serial.write(dataFile.read());
  Serial.println(F("----- energy.csv END -----"));
  dataFile.close();
}

void processCommand(char *line) {
  // Trim leading spaces.
  while (*line == ' ' || *line == '\t') line++;
  if (*line == '\0') return;

  if (!strncasecmp(line, "HELP", 4)) {
    printHelp();
  } else if (!strncasecmp(line, "STATUS", 6)) {
    printStatus();
  } else if (!strncasecmp(line, "LOG", 3)) {
    takeSnapshot("SERIAL");
  } else if (!strncasecmp(line, "SHOW", 4)) {
    showLogFile();
  } else if (!strncasecmp(line, "INTERVAL", 8)) {
    long seconds = atol(line + 8);
    if (seconds >= 2 && seconds <= 60) {
      loggingIntervalMs = (unsigned long)seconds * 1000UL;
      lastLogMs = millis();
      Serial.print(F("[OK] Logging interval = "));
      Serial.print(seconds);
      Serial.println(F(" seconds."));
    } else {
      Serial.println(F("[ERROR] Use INTERVAL 2 to INTERVAL 60."));
    }
  } else if (!strncasecmp(line, "TARIFF", 6)) {
    float newTariff = atof(line + 6);
    if (newTariff >= 0.0f && newTariff <= 1000.0f) {
      tariffPerKWh = newTariff;
      estimatedCost = energyKWh * tariffPerKWh;
      Serial.print(F("[OK] Example tariff = Rs "));
      Serial.print(tariffPerKWh, 2);
      Serial.println(F(" per kWh."));
      refreshDisplay();
    } else {
      Serial.println(F("[ERROR] Tariff must be between 0 and 1000."));
    }
  } else if (!strncasecmp(line, "RESET", 5)) {
    energyKWh = 0.0f;
    estimatedCost = 0.0f;
    Serial.println(F("[OK] Session energy and estimated cost reset. Existing CSV records are kept."));
    refreshDisplay();
    appendRecord("RESET");
  } else {
    Serial.println(F("Unknown command. Type HELP."));
  }
}

void handleSerial() {
  static char buffer[SERIAL_BUFFER_SIZE];
  static uint8_t index = 0;

  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      buffer[index] = '\0';
      index = 0;
      processCommand(buffer);
    } else if (index < SERIAL_BUFFER_SIZE - 1) {
      buffer[index++] = c;
    }
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(VOLTAGE_PIN, INPUT);
  pinMode(CURRENT_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onButtonInterrupt, FALLING);

  Wire.begin();
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (oledReady) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(F("SMART ENERGY METER"));
    display.println(F("Wokwi simulation"));
    display.display();
  }

  Serial.println(F("===================================="));
  Serial.println(F("       SMART ENERGY METER"));
  Serial.println(F("       SIMULATION MODEL"));
  Serial.println(F("===================================="));
  Serial.println(F("Potentiometers simulate sensor outputs."));
  Serial.println(F("Do NOT connect this project to mains."));

  sdReady = SD.begin(SD_CS_PIN);
  if (sdReady) {
    Serial.println(F("SD card: OK"));
    if (!SD.exists(LOG_FILE)) {
      File dataFile = SD.open(LOG_FILE, FILE_WRITE);
      if (dataFile) {
        dataFile.println(F("uptime_s,voltage_V,current_A,power_W,energy_kWh,tariff_Rs_per_kWh,cost_Rs,trigger"));
        dataFile.close();
      }
    }
    Serial.println(F("CSV file ready: energy.csv"));
  } else {
    Serial.println(F("SD card: ERROR"));
  }

  lastMeasureMs = millis();
  lastLogMs = millis();
  takeSnapshot("STARTUP");
  printHelp();
}

void loop() {
  unsigned long now = millis();
  if (updateMeasurementsAndEnergy(now)) {
    refreshDisplay();
  }

  bool requestManualLog = false;
  noInterrupts();
  if (buttonEvent) {
    buttonEvent = false;
    requestManualLog = true;
  }
  interrupts();

  if (requestManualLog && (now - lastButtonAcceptedMs >= 250UL)) {
    lastButtonAcceptedMs = now;
    takeSnapshot("BUTTON");
  }

  if (now - lastLogMs >= loggingIntervalMs) {
    lastLogMs = now;
    takeSnapshot("AUTO");
  }

  handleSerial();
}
