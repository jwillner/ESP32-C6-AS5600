#include <Arduino.h>
#include <Wire.h>

// → ggf. an dein Board anpassen
#define SDA_PIN 6
#define SCL_PIN 7
#define AS5600_ADDR 0x36

// --- Helper: I2C-Reads ---
uint8_t read8(uint8_t reg) {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);          // Repeated start
  Wire.requestFrom(AS5600_ADDR, 1);
  return Wire.available() ? Wire.read() : 0;
}

uint16_t read16(uint8_t reg) {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(AS5600_ADDR, 2);
  uint16_t v = 0;
  if (Wire.available() == 2) {
    v = (uint16_t)Wire.read() << 8;
    v |= Wire.read();
  }
  return v;
}

// --- AS5600: Nutzfunktionen ---
uint16_t readRawAngle12() {             // 12 Bit
  return read16(0x0C) & 0x0FFF;         // RAW_ANGLE (MSB 0x0C, LSB 0x0D)
}
uint16_t readAngle12() {                // 12 Bit (inkl. allfälliger Zero-Offset-Programmierung)
  return read16(0x0E) & 0x0FFF;         // ANGLE (MSB 0x0E, LSB 0x0F)
}
uint8_t  readStatus() {                 // MD/ML/MH-Flags
  return read8(0x0B);
}
uint8_t  readAGC() {                    // Automatic Gain Control
  return read8(0x1A);
}
uint16_t readMagnitude12() {            // Feldstärke (12 Bit)
  return read16(0x1B) & 0x0FFF;         // MAGNITUDE (MSB 0x1B, LSB 0x1C)
}

void printStatus(uint8_t st) {
  bool MH = st & 0x08;  // Magnetfeld zu hoch
  bool ML = st & 0x10;  // Magnetfeld zu niedrig
  bool MD = st & 0x20;  // Magnet erkannt
  Serial.print("Status: ");
  Serial.print("MD="); Serial.print(MD);
  Serial.print(" ML="); Serial.print(ML);
  Serial.print(" MH="); Serial.print(MH);
  Serial.print("  => ");
  if (!MD) Serial.println("Kein Magnet erkannt");
  else if (ML) Serial.println("Magnetfeld ZU SCHWACH");
  else if (MH) Serial.println("Magnetfeld ZU STARK");
  else Serial.println("Magnet OK");
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nAS5600 Auslesen (ESP32-C6)");

  pinMode(SDA_PIN, INPUT_PULLUP);
  pinMode(SCL_PIN, INPUT_PULLUP);
  Wire.begin(SDA_PIN, SCL_PIN);
}

void loop() {
  // Winkel
  uint16_t raw12 = readRawAngle12();
  uint16_t ang12 = readAngle12();
  float raw_deg = raw12 * 360.0f / 4096.0f;
  float ang_deg = ang12 * 360.0f / 4096.0f;

  // Status + Feldstärke
  uint8_t st = readStatus();
  uint8_t agc = readAGC();
  uint16_t mag = readMagnitude12();

  Serial.print("RAW_ANGLE: ");
  Serial.print(raw12);
  Serial.print(" (");
  Serial.print(raw_deg, 2);
  Serial.print("°)  |  ANGLE: ");
  Serial.print(ang12);
  Serial.print(" (");
  Serial.print(ang_deg, 2);
  Serial.println("°)");

  Serial.print("AGC: ");
  Serial.print(agc);
  Serial.print("   Magnitude: ");
  Serial.println(mag);

  printStatus(st);
  Serial.println("-----------------------------");

  delay(300);
}