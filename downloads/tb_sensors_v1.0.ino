/*
  tb_sensors_v1.0.ino  —  Test bench: miBot's senses, live (PIR, bumpers, sonar, lasers, encoders)
  ----------------------------------------------------------------------------------------------
  Part:        MCP23017 0x20 (board B): A0 PIR, A1 bumper L, A2 bumper R, A3 sonar TRIG,
               A4 laser-front XSHUT, A5 laser-rear XSHUT.
               Sonar RCWL-1601 ECHO -> GPIO 45.  Lasers VL53L0X x2 on I2C.
               Wheel encoders: left A -> GPIO 48, right A -> GPIO 46.
  Board:       ESP32-S3 in miBot (SDA 41, SCL 42)
  Toolchain:   Arduino IDE, ESP32 core 3.x
               Library Manager: "VL53L0X" by Pololu (only library needed)
  Port:        COM (UART) port, Tools > USB CDC On Boot: Disabled. Bench 5V into J3.
  Date:        2026-12-16
  Result:      PENDING

  What it does
  At start-up it wakes the lasers one at a time and moves the rear one to 0x30 (so both can
  share the bus), then prints one live line every half second:
    PIR yes/-- | BUMP L R | SONAR cm | LASER F mm R mm | ENC L count R count
  Try each one: wave at the PIR, press each bumper, hold a hand in front of the sonar and each
  laser, and turn each wheel by hand (the encoder count should climb).
  Commands: z = zero the encoder counts, h = help.

  Notes
  - The PIR needs ~30-60 s after power-up to settle and may show "yes" at random until then.
  - Bumpers read pressed when the switch closes to GND (J19); the MCP's pull-ups hold them high.
  - GPIO 48 also drives the board's own RGB LED: it flickers while the left wheel turns. Harmless.
  - Laser reading 8190 or "--" = nothing in range (about 1.2 m+) or not answering.
*/

#include <Wire.h>
#include <VL53L0X.h>

#define PIN_SDA 41
#define PIN_SCL 42
#define PIN_ECHO 45
#define PIN_ENC_L 48
#define PIN_ENC_R 46
#define MCP 0x20

// MCP23017 port A bits
#define B_PIR   0
#define B_BMPL  1
#define B_BMPR  2
#define B_TRIG  3
#define B_XSHF  4
#define B_XSHR  5

VL53L0X laserF, laserR;
bool okF = false, okR = false;
volatile long encL = 0, encR = 0;
uint8_t olatA = 0;

void IRAM_ATTR isrL() { encL++; }
void IRAM_ATTR isrR() { encR++; }

// ---------- MCP23017 ----------
void mcpWrite(uint8_t reg, uint8_t v) { Wire.beginTransmission(MCP); Wire.write(reg); Wire.write(v); Wire.endTransmission(); }
uint8_t mcpRead(uint8_t reg) {
  Wire.beginTransmission(MCP); Wire.write(reg); Wire.endTransmission(false);
  Wire.requestFrom(MCP, 1); return Wire.available() ? Wire.read() : 0xFF;
}
void pinA(uint8_t bit, bool high) { if (high) olatA |= (1 << bit); else olatA &= ~(1 << bit); mcpWrite(0x14, olatA); }

bool mcpInit() {
  Wire.beginTransmission(MCP);
  if (Wire.endTransmission() != 0) return false;
  olatA = 0;
  mcpWrite(0x14, olatA);                                   // OLATA: all low (lasers off, TRIG low)
  mcpWrite(0x00, (1 << B_PIR) | (1 << B_BMPL) | (1 << B_BMPR) | 0xC0);   // IODIRA: inputs A0-A2, A6-A7; outputs A3-A5
  mcpWrite(0x0C, (1 << B_BMPL) | (1 << B_BMPR));            // GPPUA: pull-ups on the bumpers
  return true;
}

// ---------- sonar ----------
int sonarCm() {
  pinA(B_TRIG, true); delayMicroseconds(15); pinA(B_TRIG, false);   // I2C makes this pulse ~100 us: fine
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 30000);
  return us ? (int)(us / 58) : -1;
}

// ---------- lasers ----------
void lasersInit() {
  pinA(B_XSHF, false); pinA(B_XSHR, false); delay(20);     // both asleep
  pinA(B_XSHR, true); delay(20);                           // wake the rear one only
  laserR.setTimeout(100);
  if (laserR.init()) { laserR.setAddress(0x30); okR = true; }
  pinA(B_XSHF, true); delay(20);                           // now wake the front one (stays 0x29)
  laserF.setTimeout(100);
  if (laserF.init()) okF = true;
  if (okF) laserF.startContinuous(50);
  if (okR) laserR.startContinuous(50);
  Serial.printf("%s: front laser at 0x29\n", okF ? "PASS" : "FAIL");
  Serial.printf("%s: rear laser moved to 0x30\n", okR ? "PASS" : "FAIL");
}

String laserTxt(VL53L0X &l, bool ok) {
  if (!ok) return "--";
  uint16_t mm = l.readRangeContinuousMillimeters();
  if (l.timeoutOccurred() || mm >= 8000) return "--";
  return String(mm);
}

void help() {
  Serial.println("\nLive line every 0.5 s. Wave, press, block, turn. Commands: z zero encoders | h help");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== tb_sensors_v1.0 : PIR, bumpers, sonar, lasers, encoders ===");
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  if (!mcpInit()) { Serial.println("FAIL: no MCP23017 at 0x20"); while (true) delay(1000); }
  Serial.println("PASS: MCP23017 at 0x20");
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_ENC_L, INPUT_PULLUP); pinMode(PIN_ENC_R, INPUT_PULLUP);
  attachInterrupt(PIN_ENC_L, isrL, CHANGE);
  attachInterrupt(PIN_ENC_R, isrR, CHANGE);
  lasersInit();
  Serial.println("PIR settling: give it 30-60 s before trusting it.");
  help();
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read(); delay(20); while (Serial.available()) Serial.read();
    if (c == 'z') { encL = encR = 0; Serial.println("encoders zeroed"); }
    if (c == 'h') help();
  }
  uint8_t a = mcpRead(0x12);                                  // GPIOA
  bool pir = a & (1 << B_PIR);
  bool bl = !(a & (1 << B_BMPL)), br = !(a & (1 << B_BMPR));  // pressed = LOW
  int cm = sonarCm();
  String f = laserTxt(laserF, okF), r = laserTxt(laserR, okR);
  Serial.printf("PIR %s | BUMP L %s R %s | SONAR %s cm | LASER F %s mm R %s mm | ENC L %ld R %ld\n",
                pir ? "yes" : "--", bl ? "PRESSED" : "-", br ? "PRESSED" : "-",
                cm < 0 ? "--" : String(cm).c_str(), f.c_str(), r.c_str(), encL, encR);
  delay(500);
}
