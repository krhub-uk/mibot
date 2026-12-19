/*
  tb_sonar_direct_v1.1.ino - miBot SONAR on its real wiring: TRIG via MCP GPA3, ECHO GPIO 45
  ----------------------------------------------------------------------------------------
  Board:  miBot, veroboard V1.7.5, Freenove ESP32-S3 CAM (N16R8), esp32 core 3.x
  Port:   COM (UART), Tools > USB CDC On Boot: Disabled
  Libraries: none to install
  Date:   2026-12-18   Result: PASS (after fitting the missing copper-side jumper 4)

  Sonar (RCWL-1601) plugged into J6 as built, no jumpers.
  Serial 115200: one line every half second. Hold a book 20-30 cm in front.
  Reads: ALIVE (distance) / ALIVE nothing in range / SILENT / ECHO STUCK HIGH.
*/

#include <Wire.h>

// ------------------- SETTINGS -------------------
const int ECHO_PIN = 45;   // J6 ECHO
const int I2C_SDA  = 41;
const int I2C_SCL  = 42;
const int MCP      = 0x20;
const int TRIG_BIT = 3;    // MCP GPA3 = sonar TRIG
// ------------------------------------------------

uint8_t olatA = 0x80;      // screen RES high, TRIG low, lasers off

// Write MCP port A outputs
void mcpWriteA() {
  Wire.beginTransmission(MCP);
  Wire.write(0x14);        // OLATA
  Wire.write(olatA);
  Wire.endTransmission();
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== tb_sonar_direct_v1.1 : TRIG via MCP GPA3, ECHO 45 ===");

  Wire.begin(I2C_SDA, I2C_SCL, 400000);

  // Same MCP set-up as the smoke test
  mcpWriteA();
  Wire.beginTransmission(MCP);
  Wire.write(0x00);        // IODIRA
  Wire.write(0x47);        // A0-A2 + A6 inputs; A3 TRIG, A4/A5 XSHUT, A7 RES outputs
  bool mcpOK = (Wire.endTransmission() == 0);
  Serial.println(mcpOK ? "MCP ready, TRIG on GPA3" : "MCP did not answer");

  pinMode(ECHO_PIN, INPUT);            // the board's 10k holds it LOW
  delay(100);
}

void loop() {
  // ECHO should rest LOW before each ping
  if (digitalRead(ECHO_PIN) == HIGH) {
    Serial.println("ECHO STUCK HIGH");
    delay(500);
    return;
  }

  // Trigger through the MCP (I2C makes this pulse about 50-100 us, which is fine)
  olatA |= (1 << TRIG_BIT);  mcpWriteA();
  delayMicroseconds(15);
  olatA &= ~(1 << TRIG_BIT); mcpWriteA();

  // Long timeout, so "nothing in range" isn't mistaken for "dead"
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 200000);

  if (us == 0)          Serial.println("SILENT: no echo pulse at all");
  else if (us > 25000)  Serial.printf("ALIVE, nothing in range (%lu us)\n", us);
  else                  Serial.printf("ALIVE: %.1f cm (%lu us)\n", us / 58.0, us);

  delay(500);
}
