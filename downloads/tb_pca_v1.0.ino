/*
  tb_pca_v1.0.ino  —  Test bench: everything hanging off the PCA9685 (+ the MPU6050 beside it)
  ------------------------------------------------------------------------------------------
  Part:        PCA9685 (0x40) driving: ch0 servo, ch1-4 DRV8833 IN1-IN4 (wheel motors),
               ch5 buzz driver mini-board, ch6 DRV8833 EEP/sleep, ch7 dish LED.
               MPU6050 (0x68) on the PCA's far-end header.
  Board:       ESP32-S3-DevKitC-1 N16R8 in miBot (SDA 41, SCL 42)
  Toolchain:   Arduino IDE, ESP32 core 3.x, no extra libraries (talks to the chips directly)
  Port:        COM (UART) port, Tools > USB CDC On Boot: Disabled
  Date:        2026-12-16
  Result:      PENDING

  BEFORE YOU START
  - Power from the bench supply (5V into J3), not the battery yet.
  - Wheels OFF the desk: stand miBot on a box so the wheels spin freely.
  - Servo: if its horn is linked to something that can jam, command C (centre) first and
    check where centre sits before running the sweep. The sweep is gentle (1.2-1.8 ms).
  - Nothing moves at power-up: everything starts OFF and the DRV8833 asleep.

  Serial 115200 commands (type a letter, press Enter):
    c = servo to centre          s = servo gentle sweep
    l = left wheel  fwd/back     r = right wheel fwd/back   (40% speed, 1.5 s each way)
    b = buzz: 3 taps + a purr    d = dish LED fade up/down
    m = MPU6050 readout 5 s (tilt miBot and watch the numbers)
    a = run all in order         x = ALL STOP (outputs off, DRV asleep)   h = help

  If nothing at all moves: the PCA's OE pin must be LOW (most boards pull it low; you left
  it empty, which is fine). If a wheel spins backwards: swap that motor's M1 and M2.
*/

#include <Wire.h>

#define PIN_SDA 41
#define PIN_SCL 42
#define PCA 0x40
#define MPU 0x68

#define CH_SERVO 0
#define CH_IN1   1   // DRV8833 A = left wheel
#define CH_IN2   2
#define CH_IN3   3   // DRV8833 B = right wheel
#define CH_IN4   4
#define CH_BUZZ  5
#define CH_EEP   6   // DRV8833 sleep: HIGH = awake
#define CH_DISH  7

// ---------- PCA9685 ----------
void pcaWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(PCA); Wire.write(reg); Wire.write(val); Wire.endTransmission();
}

void pcaSet(uint8_t ch, uint16_t on, uint16_t off) {
  Wire.beginTransmission(PCA);
  Wire.write(0x06 + 4 * ch);
  Wire.write(on & 0xFF); Wire.write(on >> 8); Wire.write(off & 0xFF); Wire.write(off >> 8);
  Wire.endTransmission();
}

void chOff(uint8_t ch)  { pcaSet(ch, 0, 0x1000); }          // full off
void chOn(uint8_t ch)   { pcaSet(ch, 0x1000, 0); }          // full on
void chDuty(uint8_t ch, float d) {                           // 0..1
  if (d <= 0) { chOff(ch); return; }
  if (d >= 1) { chOn(ch); return; }
  pcaSet(ch, 0, (uint16_t)(d * 4095));
}
void servoUs(uint16_t us) { pcaSet(CH_SERVO, 0, (uint32_t)us * 4096 / 20000); }   // 50 Hz frame

bool pcaInit() {
  Wire.beginTransmission(PCA);
  if (Wire.endTransmission() != 0) return false;
  pcaWrite(0x00, 0x10);           // MODE1: sleep so the prescaler can be set
  pcaWrite(0xFE, 121);            // 25 MHz / (4096 * 50 Hz) - 1 = 121  -> 50 Hz for the servo
  pcaWrite(0x01, 0x04);           // MODE2: totem-pole outputs
  pcaWrite(0x00, 0x20);           // MODE1: wake, auto-increment
  delay(2);
  for (uint8_t ch = 0; ch < 16; ch++) chOff(ch);
  return true;
}

void allStop() {
  for (uint8_t ch = 0; ch < 16; ch++) chOff(ch);    // also sends EEP low = DRV asleep
  Serial.println("ALL STOP: outputs off, DRV8833 asleep, servo limp");
}

// ---------- tests ----------
void servoCentre() { Serial.println("SERVO: centre (1.5 ms)"); servoUs(1500); delay(600); }

void servoSweep() {
  Serial.println("SERVO: gentle sweep 1.2 -> 1.8 ms and back");
  servoUs(1500); delay(500);
  for (int us = 1500; us <= 1800; us += 10) { servoUs(us); delay(20); }
  for (int us = 1800; us >= 1200; us -= 10) { servoUs(us); delay(20); }
  for (int us = 1200; us <= 1500; us += 10) { servoUs(us); delay(20); }
  Serial.println("  PASS if it moved smoothly both ways and came back to centre");
}

void wheel(const char* name, uint8_t inA, uint8_t inB) {
  Serial.printf("%s WHEEL: forward 1.5 s, stop, backward 1.5 s (40%%)\n", name);
  chOn(CH_EEP); delay(5);                               // wake the DRV8833
  chDuty(inA, 0.4); chOff(inB); delay(1500);            // forward
  chOff(inA); chOff(inB); delay(500);                   // coast
  chOff(inA); chDuty(inB, 0.4); delay(1500);            // backward
  chOff(inA); chOff(inB); chOff(CH_EEP);
  Serial.println("  PASS if it spun one way then the other. Wrong way round? swap its M1/M2");
}

void buzz() {
  Serial.println("BUZZ: 3 taps, then a purr");
  for (int i = 0; i < 3; i++) { chOn(CH_BUZZ); delay(120); chOff(CH_BUZZ); delay(200); }
  delay(300);
  for (int i = 0; i < 12; i++) { chDuty(CH_BUZZ, 0.55); delay(90); chOff(CH_BUZZ); delay(110); }
  chOff(CH_BUZZ);
  Serial.println("  PASS if you felt/heard both. Nothing? check the mini-board (stripe on V+, 2N3904 flat side right)");
}

void dish() {
  Serial.println("DISH LED: fade up, fade down");
  for (int i = 0; i <= 100; i++) { chDuty(CH_DISH, (i / 100.0f) * (i / 100.0f)); delay(15); }
  for (int i = 100; i >= 0; i--) { chDuty(CH_DISH, (i / 100.0f) * (i / 100.0f)); delay(15); }
  chOff(CH_DISH);
  Serial.println("  PASS if it glowed smoothly. Nothing? LED may be the wrong way round");
}

int16_t rd16() { int16_t v = Wire.read() << 8; return v | Wire.read(); }

void mpuRead() {
  Wire.beginTransmission(MPU); Wire.write(0x75); Wire.endTransmission(false);
  Wire.requestFrom(MPU, 1);
  uint8_t who = Wire.available() ? Wire.read() : 0;
  if (who != 0x68 && who != 0x70 && who != 0x72) { Serial.printf("MPU: FAIL (WHO_AM_I = 0x%02X)\n", who); return; }
  Wire.beginTransmission(MPU); Wire.write(0x6B); Wire.write(0); Wire.endTransmission();   // wake
  delay(50);
  Serial.println("MPU6050: 5 s readout. Flat on the desk: az about +1.00 g, ax/ay near 0, gyro near 0");
  for (int i = 0; i < 10; i++) {
    Wire.beginTransmission(MPU); Wire.write(0x3B); Wire.endTransmission(false);
    Wire.requestFrom(MPU, 14);
    if (Wire.available() < 14) { Serial.println("  read failed"); return; }
    float ax = rd16() / 16384.0f, ay = rd16() / 16384.0f, az = rd16() / 16384.0f;
    float tc = rd16() / 340.0f + 36.53f;
    float gx = rd16() / 131.0f, gy = rd16() / 131.0f, gz = rd16() / 131.0f;
    Serial.printf("  acc g  x %+5.2f  y %+5.2f  z %+5.2f   gyro deg/s  x %+6.1f  y %+6.1f  z %+6.1f   %4.1f C\n",
                  ax, ay, az, gx, gy, gz, tc);
    delay(500);
  }
  Serial.println("  PASS if the numbers change when you tilt and turn miBot");
}

void help() {
  Serial.println("\nCommands: c centre | s sweep | l left | r right | b buzz | d dish | m MPU | a all | x STOP | h help");
}

// ---------- setup / loop ----------
void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== tb_pca_v1.0 : PCA9685 servo, wheels, buzz, dish LED + MPU6050 ===");
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  if (pcaInit()) Serial.println("PASS: PCA9685 found at 0x40, all outputs off, DRV asleep");
  else { Serial.println("FAIL: no PCA9685 at 0x40 (check J1 and run tb_i2c_scan)"); while (true) delay(1000); }
  Serial.println("Wheels off the desk? Servo free to move? Then pick a test.");
  help();
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  delay(20);
  while (Serial.available()) Serial.read();
  switch (c) {
    case 'c': servoCentre(); break;
    case 's': servoSweep(); break;
    case 'l': wheel("LEFT", CH_IN1, CH_IN2); break;
    case 'r': wheel("RIGHT", CH_IN3, CH_IN4); break;
    case 'b': buzz(); break;
    case 'd': dish(); break;
    case 'm': mpuRead(); break;
    case 'a': servoCentre(); servoSweep(); wheel("LEFT", CH_IN1, CH_IN2); wheel("RIGHT", CH_IN3, CH_IN4);
              buzz(); dish(); mpuRead(); break;
    case 'x': allStop(); return;
    case 'h': help(); return;
    default: return;
  }
  Serial.println("done.");
  help();
}
