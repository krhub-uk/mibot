/*
  tb_mibot_smoke_v1.5.ino - miBot SMOKE TEST: one letter per part, each loops until stopped
  ----------------------------------------------------------------------------------------
  Board: miBot, veroboard V1.7.5, Freenove ESP32-S3 CAM (N16R8), esp32 core 3.x
  Port: COM (UART), Tools > USB CDC On Boot: Disabled. Bench 5V into J3 (servo, wheels, LEDs need it).
  Libraries: Adafruit ST7789 (+ GFX), Adafruit NeoPixel, VL53L0X by Pololu. ESP_I2S is built in.
  Date: 2026-12-19   Result: PASS (every part; battery gauge waits for a protected cell)
  v1.2: one letter per part; every test loops until you type x + Enter.
  v1.3: gentler drive on the I2S clock pins (BCLK 14, WS 21) to stop ringing with both mics plugged in.
  v1.4: t = touch pads (TTP223 x3 on J18: GPB5, GPB6, GPA6).
  v1.5: servo swings to the dish's safe limits, 800-2200 us (about 63 deg each way); left wheel fixed (spare fitted).
  Before: wheels off the desk (stand miBot on a box); servo free to move.

  Serial 115200: type a letter + Enter.
    i I2C roll-call   s screen      l LED chain    v servo
    w left wheel      e right wheel b buzz         d dish LED
    k speaker only    m mics only   r PIR          u bumpers
    o sonar           f lasers      c encoders     t touch pads
    a all, once through
    x STOP (also stops any looping test)           h help
  Parked: battery gauge (0x36) until a protected cell is fitted.

  Pin map (miBot): I2C SDA 41 / SCL 42 · screen SCK 39, MOSI 40, DC 2, CS GND, RES = MCP GPA7, BLK = MCP GPB7
  LEDs DIN 47 · sound BCLK 14, WS 21, amp DIN 1, mics SD 3 · sonar ECHO 45 (TRIG = MCP A3) · encoders L 48, R 46
  MCP A0 PIR, A1 bumper L, A2 bumper R, A4/A5 laser XSHUT F/R, touch J18 = B5, B6, A6 · PCA ch0 servo, ch1-4 DRV IN1-4, ch5 buzz, ch6 DRV EEP, ch7 dish
*/

#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_NeoPixel.h>
#include <VL53L0X.h>
#include <ESP_I2S.h>
#include "driver/gpio.h"

// ------------------- SETTINGS: change these -------------------
const uint32_t PAUSE_MS   = 1000;   // pause between rounds of a looping test
const uint32_t PING_MS    = 1000;   // sonar: one ping a second
const uint32_t PRINT_MS   = 500;    // live sensors: one line every half second
const int      BEEP_VOL   = 3000;   // speaker loudness, 0 to 32000
const uint32_t ALL_LIVE_MS = 3000;  // in 'a', each live sensor runs this long
const int      CLOCK_DRIVE = 0;     // I2S clock pin strength: 0 gentlest ... 3 strongest (ESP32 default is 2)
// ------------- Don't change anything below this line -----------

// ---------------- pins ----------------
#define I2C_SDA 41
#define I2C_SCL 42
#define TFT_SCK 39
#define TFT_MOSI 40
#define TFT_DC 2
#define LED_PIN 47
#define LED_COUNT 24
#define I2S_BCLK 14
#define I2S_WS 21
#define AMP_DIN 1
#define MIC_SD 3
#define ECHO_PIN 45
#define ENC_L 48
#define ENC_R 46
#define MCP 0x20
#define PCA 0x40
#define MPU 0x68
#define GAUGE 0x36

Adafruit_ST7789 tft(&SPI, -1, TFT_DC, -1);
Adafruit_NeoPixel leds(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
VL53L0X laserF, laserR;
I2SClass i2s;
bool okF = false, okR = false, mcpOK = false, pcaOK = false;
uint8_t olatA = 0x80, olatB = 0x00;
volatile long encL = 0, encR = 0;
bool stopFlag = false;              // raised when you type a letter during a test
void IRAM_ATTR isrL() { encL++; }
void IRAM_ATTR isrR() { encR++; }

// ---------------- small helpers ----------------
bool present(uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }
void wr(uint8_t dev, uint8_t reg, uint8_t v) { Wire.beginTransmission(dev); Wire.write(reg); Wire.write(v); Wire.endTransmission(); }
uint8_t rd(uint8_t dev, uint8_t reg) { Wire.beginTransmission(dev); Wire.write(reg); Wire.endTransmission(false); Wire.requestFrom(dev, (uint8_t)1); return Wire.available() ? Wire.read() : 0xFF; }
void mcpA(uint8_t bit, bool h) { if (h) olatA |= (1 << bit); else olatA &= ~(1 << bit); wr(MCP, 0x14, olatA); }
void mcpB(uint8_t bit, bool h) { if (h) olatB |= (1 << bit); else olatB &= ~(1 << bit); wr(MCP, 0x15, olatB); }
void pcaSet(uint8_t ch, uint16_t on, uint16_t off) {
  Wire.beginTransmission(PCA); Wire.write(0x06 + 4 * ch);
  Wire.write(on & 0xFF); Wire.write(on >> 8); Wire.write(off & 0xFF); Wire.write(off >> 8); Wire.endTransmission();
}
void chOff(uint8_t c) { pcaSet(c, 0, 0x1000); }
void chOn(uint8_t c) { pcaSet(c, 0x1000, 0); }
void chDuty(uint8_t c, float d) { if (d <= 0) chOff(c); else if (d >= 1) chOn(c); else pcaSet(c, 0, (uint16_t)(d * 4095)); }
void servoUs(uint16_t us) { pcaSet(0, 0, (uint32_t)us * 4096 / 20000); }
void line() { Serial.println("------------------------------------------------------------"); }

// Soften the I2S clock pins (call right after i2s.begin)
void gentleClocks() {
  gpio_set_drive_capability((gpio_num_t)I2S_BCLK, (gpio_drive_cap_t)CLOCK_DRIVE);
  gpio_set_drive_capability((gpio_num_t)I2S_WS, (gpio_drive_cap_t)CLOCK_DRIVE);
}

// Did you type something? (clears it and raises the stop flag)
bool keyPressed() {
  if (Serial.available()) { while (Serial.available()) Serial.read(); stopFlag = true; }
  return stopFlag;
}
// Wait, but give up early if you type something
bool waitOrKey(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) { if (keyPressed()) return true; delay(5); }
  return false;
}
// "Live" tests run until a key, or for ms if ms > 0 (used by 'a')
bool liveOn(uint32_t t0, uint32_t ms) { return !keyPressed() && (ms == 0 || millis() - t0 < ms); }

// ======================= ROUND TESTS (one round each) =======================

// i: I2C roll-call
void testI2C() {
  struct { uint8_t a; const char* n; } want[] = {
    {0x20, "MCP23017"}, {0x29, "laser front"}, {0x30, "laser rear (moved)"}, {0x36, "battery gauge (needs the battery)"},
    {0x40, "PCA9685"}, {0x68, "MPU6050"} };
  for (auto &w : want) Serial.printf(" %s 0x%02X %s\n", present(w.a) ? "PASS" : "FAIL", w.a, w.n);
  if (present(GAUGE)) Serial.printf(" battery: %d %%\n", rd(GAUGE, 0x04));
  if (present(MPU)) {
    wr(MPU, 0x6B, 0); delay(20);
    Wire.beginTransmission(MPU); Wire.write(0x3F); Wire.endTransmission(false); Wire.requestFrom((uint8_t)MPU, (uint8_t)2);
    int16_t az = (Wire.read() << 8) | Wire.read();
    Serial.printf(" MPU az = %+.2f g (flat on the desk = about +1.00)\n", az / 16384.0f);
  }
}

// s: screen
void screenStart() {
  SPI.begin(TFT_SCK, -1, TFT_MOSI, -1);
  mcpA(7, true); delay(100); mcpA(7, false); delay(100); mcpA(7, true); delay(200); // RES pulse, v1.4 timing
  tft.init(240, 320, SPI_MODE3);
  tft.setSPISpeed(40000000);
  tft.setRotation(1);
  mcpB(7, true); // backlight on
}
void testScreen() {
  Serial.println(" screen: red, green, blue, then a face");
  tft.fillScreen(ST77XX_RED); delay(300); tft.fillScreen(ST77XX_GREEN); delay(300); tft.fillScreen(ST77XX_BLUE); delay(300);
  tft.fillScreen(ST77XX_BLACK);
  int cx = tft.width() / 2, cy = tft.height() / 2 - 20;
  tft.fillRoundRect(cx - 90, cy - 40, 60, 80, 18, ST77XX_CYAN);
  tft.fillRoundRect(cx + 30, cy - 40, 60, 80, 18, ST77XX_CYAN);
  tft.fillCircle(cx, cy + 70, 34, ST77XX_CYAN); tft.fillCircle(cx, cy + 58, 34, ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE); tft.setTextSize(2); tft.setCursor(cx - 60, tft.height() - 24); tft.print("smoke test");
  Serial.println(" LOOK: three colours, then two eyes and a smile?");
}

// l: LED chain
void testLEDs() {
  leds.setBrightness(30);
  for (int i = 0; i < LED_COUNT && !keyPressed(); i++) {
    leds.clear(); leds.setPixelColor(i, leds.Color(255, 255, 255)); leds.show(); Serial.printf(" LED %d\n", i + 1); delay(120);
  }
  const uint32_t c[] = { leds.Color(255, 0, 0), leds.Color(0, 255, 0), leds.Color(0, 0, 255) };
  for (auto col : c) { if (stopFlag) break; leds.fill(col); leds.show(); delay(400); }
  leds.clear(); leds.show();
  Serial.println(" LOOK: 1-8 bumper, 9-16 spoiler, 17-24 rear stick, then red/green/blue. First dark LED = check its DIN joint");
}

// v: servo
void testServo() {
  if (!pcaOK) { Serial.println(" FAIL: no PCA9685"); return; }
  Serial.println(" servo: centre, one limit, the other limit, centre (dish limits 800-2200 us)");
  servoUs(1500); delay(400); servoUs(800); delay(500); servoUs(2200); delay(500); servoUs(1500); delay(400); chOff(0);
}

// w / e: one wheel forward then back
void wheel(bool right) {
  if (!pcaOK) { Serial.println(" FAIL: no PCA9685"); return; }
  uint8_t a = right ? 3 : 1, b = right ? 4 : 2;
  Serial.printf(" %s wheel: forward, then back\n", right ? "RIGHT" : "LEFT");
  chOn(6); delay(5);
  chDuty(a, 0.45); chOff(b); delay(800); chOff(a); delay(300);
  chDuty(b, 0.45); delay(800); chOff(b);
  chOff(6);
}
void testWheelL() { wheel(false); }
void testWheelR() { wheel(true); }

// b: buzz motor
void testBuzz() {
  if (!pcaOK) { Serial.println(" FAIL: no PCA9685"); return; }
  Serial.println(" buzz: three taps");
  for (int i = 0; i < 3; i++) { chOn(5); delay(120); chOff(5); delay(200); }
}

// d: dish LED
void testDish() {
  if (!pcaOK) { Serial.println(" FAIL: no PCA9685"); return; }
  Serial.println(" dish LED: fade up and down");
  for (int i = 0; i <= 50; i++) { chDuty(7, (i / 50.0f) * (i / 50.0f)); delay(15); }
  for (int i = 50; i >= 0; i--) { chDuty(7, (i / 50.0f) * (i / 50.0f)); delay(15); }
  chOff(7);
}

// k: speaker only, one 0.6 s beep at 1 kHz
void testSpeaker() {
  i2s.setPins(I2S_BCLK, I2S_WS, AMP_DIN);
  if (!i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) { Serial.println(" FAIL: speaker I2S did not start"); return; }
  gentleClocks();
  Serial.printf(" speaker: beep (BCLK %d, WS %d, DIN %d, volume %d, clock drive %d)\n", I2S_BCLK, I2S_WS, AMP_DIN, BEEP_VOL, CLOCK_DRIVE);
  int16_t buf[256]; float ph = 0;
  for (int n = 0; n < 16000 * 6 / 10; n += 256) {
    for (int i = 0; i < 256; i++) { buf[i] = (int16_t)(sinf(ph) * BEEP_VOL); ph += 2 * PI * 1000 / 16000; if (ph > 2 * PI) ph -= 2 * PI; }
    i2s.write((uint8_t*)buf, sizeof(buf));
  }
  memset(buf, 0, sizeof(buf)); for (int k = 0; k < 8; k++) i2s.write((uint8_t*)buf, sizeof(buf));
  i2s.end();
  Serial.println(" LOOK: heard a beep?");
}

// ======================= LIVE TESTS (run until a key) =======================

// m: mics only
void liveMics(uint32_t ms) {
  i2s.setPins(I2S_BCLK, I2S_WS, -1, MIC_SD);
  if (!i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO)) { Serial.println(" FAIL: mic I2S did not start"); return; }
  gentleClocks();
  Serial.println(" mics: talk or clap. About -90 dB = silent mic");
  static int32_t s[512];
  uint32_t t0 = millis(), last = 0; int peakL = 0, peakR = 0;
  while (liveOn(t0, ms)) {
    size_t got = i2s.readBytes((char*)s, sizeof(s)); int n = got / 4; if (n < 2) continue;
    long long sl = 0, sr = 0; for (int i = 0; i + 1 < n; i += 2) { sl += s[i] >> 16; sr += s[i + 1] >> 16; }
    int al = sl / (n / 2), ar = sr / (n / 2), pl = 0, pr = 0;
    for (int i = 0; i + 1 < n; i += 2) { pl = max(pl, abs((int)(s[i] >> 16) - al)); pr = max(pr, abs((int)(s[i + 1] >> 16) - ar)); }
    peakL = max(peakL, pl); peakR = max(peakR, pr);
    if (millis() - last > 250) {
      last = millis();
      float dl = 20 * log10f(max(pl, 1) / 32768.0f), dr = 20 * log10f(max(pr, 1) / 32768.0f);
      Serial.printf(" mic L %5.0f dB   R %5.0f dB\n", dl, dr);
    }
  }
  i2s.end();
  Serial.printf(" %s left mic (loudest %d)   %s right mic (loudest %d)\n",
    peakL > 200 ? "PASS" : "FAIL", peakL, peakR > 200 ? "PASS" : "FAIL", peakR);
}

// r: PIR
void livePIR(uint32_t ms) {
  Serial.println(" PIR: wave in front of it (needs 30-60 s after power-up to settle)");
  uint32_t t0 = millis(), last = 0; bool seen = false;
  while (liveOn(t0, ms)) {
    bool pir = rd(MCP, 0x12) & 0x01; if (pir) seen = true;
    if (millis() - last > PRINT_MS) { last = millis(); Serial.printf(" PIR %s\n", pir ? "MOVEMENT" : "--"); }
    delay(10);
  }
  Serial.printf(" %s PIR\n", seen ? "PASS" : "----");
}

// u: bumpers
void liveBumpers(uint32_t ms) {
  Serial.println(" bumpers: press each one");
  uint32_t t0 = millis(); int pL = 0, pR = 0; bool lastL = false, lastR = false;
  while (liveOn(t0, ms)) {
    uint8_t a = rd(MCP, 0x12);
    bool bl = !(a & 0x02), br = !(a & 0x04);
    if (bl && !lastL) { pL++; Serial.printf(" LEFT pressed (%d)\n", pL); }
    if (br && !lastR) { pR++; Serial.printf(" RIGHT pressed (%d)\n", pR); }
    lastL = bl; lastR = br;
    delay(10);
  }
  Serial.printf(" %s bumper L   %s bumper R\n", pL ? "PASS" : "----", pR ? "PASS" : "----");
}

// o: sonar
int sonarCm() {
  if (digitalRead(ECHO_PIN) == HIGH) return -2;          // ECHO stuck high
  mcpA(3, true); delayMicroseconds(15); mcpA(3, false);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 30000);
  return us ? (int)(us / 58) : -1;
}
void liveSonar(uint32_t ms) {
  Serial.println(" sonar: move your hand in front of it");
  uint32_t t0 = millis(), last = 0; bool seen = false;
  while (liveOn(t0, ms)) {
    if (millis() - last > PING_MS) {
      last = millis();
      int cm = sonarCm();
      if (cm >= 0) { seen = true; Serial.printf(" SONAR %d cm\n", cm); }
      else Serial.println(cm == -2 ? " SONAR ECHO STUCK HIGH" : " SONAR --");
    }
    delay(10);
  }
  Serial.printf(" %s sonar\n", seen ? "PASS" : "----");
}

// f: lasers
String laserMm(VL53L0X &l, bool ok) {
  if (!ok) return "--";
  uint16_t mm = l.readRangeContinuousMillimeters();
  return (l.timeoutOccurred() || mm >= 8000) ? String("--") : String(mm);
}
void liveLasers(uint32_t ms) {
  Serial.printf(" lasers: block each one (front %s, rear %s at start-up)\n", okF ? "found" : "MISSING", okR ? "found" : "MISSING");
  uint32_t t0 = millis(), last = 0;
  while (liveOn(t0, ms)) {
    if (millis() - last > PRINT_MS) {
      last = millis();
      Serial.printf(" LASER front %s mm   rear %s mm\n", laserMm(laserF, okF).c_str(), laserMm(laserR, okR).c_str());
    }
    delay(10);
  }
}

// c: encoders
void liveEncoders(uint32_t ms) {
  Serial.println(" encoders: turn each wheel by hand");
  encL = encR = 0;
  uint32_t t0 = millis(), last = 0;
  while (liveOn(t0, ms)) {
    if (millis() - last > PRINT_MS) { last = millis(); Serial.printf(" ENC L %ld   R %ld\n", encL, encR); }
    delay(10);
  }
  Serial.printf(" %s encoder L   %s encoder R\n", encL ? "PASS" : "----", encR ? "PASS" : "----");
}

// t: touch pads (TTP223 output goes HIGH while touched)
void liveTouch(uint32_t ms) {
  Serial.println(" touch: tap each pad (keep hands off for a second after power-up)");
  uint32_t t0 = millis();
  bool last[3] = { false, false, false }; int taps[3] = { 0, 0, 0 };
  while (liveOn(t0, ms)) {
    uint8_t a = rd(MCP, 0x12), b = rd(MCP, 0x13);
    bool now[3] = { (bool)(b & 0x20), (bool)(b & 0x40), (bool)(a & 0x40) };   // pad 1 GPB5, pad 2 GPB6, pad 3 GPA6
    for (int i = 0; i < 3; i++) {
      if (now[i] && !last[i]) { taps[i]++; Serial.printf(" TOUCH %d (%d)\n", i + 1, taps[i]); }
      last[i] = now[i];
    }
    delay(10);
  }
  Serial.printf(" %s pad 1   %s pad 2   %s pad 3\n", taps[0] ? "PASS" : "----", taps[1] ? "PASS" : "----", taps[2] ? "PASS" : "----");
}

// ======================= running the tests =======================

void allStop() {
  if (pcaOK) for (uint8_t c = 0; c < 16; c++) chOff(c);
  leds.clear(); leds.show();
  Serial.println("ALL STOP: PCA outputs off, DRV asleep, LEDs off");
}
void help() {
  line();
  Serial.println("i I2C | s screen | l LEDs | v servo | w wheel L | e wheel R | b buzz | d dish");
  Serial.println("k speaker | m mics | r PIR | u bumpers | o sonar | f lasers | c encoders | t touch | a all once | x STOP");
  Serial.println("Each test loops until you type x + Enter.");
}
// Repeat a round test until a key is typed
void repeatTest(const char* name, void (*f)()) {
  line(); Serial.printf("%s: looping (type x + Enter to stop)\n", name);
  for (int round = 1; !stopFlag; round++) {
    Serial.printf("--- %s, round %d\n", name, round);
    f();
    waitOrKey(PAUSE_MS);
  }
  allStop();
}
// Run a live test until a key is typed
void runLive(const char* name, void (*f)(uint32_t)) {
  line(); Serial.printf("%s: live (type x + Enter to stop)\n", name);
  f(0);
  allStop();
}
// a: every test once, live ones for ALL_LIVE_MS each
void runAllOnce() {
  line(); Serial.println("ALL, once through (type x + Enter to stop)");
  void (*rounds[])() = { testI2C, testScreen, testLEDs, testServo, testWheelL, testWheelR, testBuzz, testDish, testSpeaker };
  const char* rn[] = { "I2C", "screen", "LEDs", "servo", "wheel L", "wheel R", "buzz", "dish", "speaker" };
  for (int i = 0; i < 9 && !keyPressed(); i++) { Serial.printf("--- %s\n", rn[i]); rounds[i](); }
  void (*lives[])(uint32_t) = { liveMics, livePIR, liveBumpers, liveSonar, liveLasers, liveEncoders, liveTouch };
  const char* ln[] = { "mics", "PIR", "bumpers", "sonar", "lasers", "encoders", "touch" };
  for (int i = 0; i < 7 && !keyPressed(); i++) { Serial.printf("--- %s, %lu s\n", ln[i], ALL_LIVE_MS / 1000); lives[i](ALL_LIVE_MS); }
  allStop();
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== tb_mibot_smoke_v1.5 : miBot smoke test ===");
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  Wire.setTimeOut(50);

  mcpOK = present(MCP);
  if (mcpOK) {
    wr(MCP, 0x14, olatA); wr(MCP, 0x15, olatB); // RES high, lasers off, TRIG low, backlight off
    wr(MCP, 0x00, 0x47); // IODIRA: A0-A2 + A6 inputs; A3 TRIG, A4/A5 XSHUT, A7 RES outputs
    wr(MCP, 0x01, 0x7F); // IODIRB: B7 BLK output
    wr(MCP, 0x0C, 0x06); // pull-ups on the bumpers
  }
  Serial.printf("%s: MCP23017\n", mcpOK ? "PASS" : "FAIL");

  pcaOK = present(PCA);
  if (pcaOK) { wr(PCA, 0x00, 0x10); wr(PCA, 0xFE, 121); wr(PCA, 0x01, 0x04); wr(PCA, 0x00, 0x20); delay(2); for (uint8_t c = 0; c < 16; c++) chOff(c); }
  Serial.printf("%s: PCA9685 (all outputs off)\n", pcaOK ? "PASS" : "FAIL");

  if (mcpOK) { // lasers: rear to 0x30, front stays 0x29
    mcpA(4, false); mcpA(5, false); delay(20);
    mcpA(5, true); delay(20); laserR.setTimeout(100); if (laserR.init()) { laserR.setAddress(0x30); okR = true; }
    mcpA(4, true); delay(20); laserF.setTimeout(100); if (laserF.init()) okF = true;
    if (okF) laserF.startContinuous(50);
    if (okR) laserR.startContinuous(50);
    screenStart();
    tft.fillScreen(ST77XX_BLACK); tft.setTextColor(ST77XX_WHITE); tft.setTextSize(3); tft.setCursor(20, 100); tft.print("miBot smoke");
  }
  Serial.printf("%s: laser front %s: laser rear\n", okF ? "PASS" : "FAIL", okR ? "PASS" : "FAIL");

  leds.begin(); leds.clear(); leds.show();
  pinMode(ECHO_PIN, INPUT);
  pinMode(ENC_L, INPUT_PULLUP); pinMode(ENC_R, INPUT_PULLUP);
  attachInterrupt(ENC_L, isrL, CHANGE); attachInterrupt(ENC_R, isrR, CHANGE);
  Serial.println("Ready. Wheels off the desk? Then type a letter.");
  help();
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read(); delay(20); while (Serial.available()) Serial.read();
  stopFlag = false;
  switch (c) {
    case 'i': repeatTest("I2C", testI2C); break;
    case 's': repeatTest("screen", testScreen); break;
    case 'l': repeatTest("LEDs", testLEDs); break;
    case 'v': repeatTest("servo", testServo); break;
    case 'w': repeatTest("left wheel", testWheelL); break;
    case 'e': repeatTest("right wheel", testWheelR); break;
    case 'b': repeatTest("buzz", testBuzz); break;
    case 'd': repeatTest("dish LED", testDish); break;
    case 'k': repeatTest("speaker", testSpeaker); break;
    case 'm': runLive("mics", liveMics); break;
    case 'r': runLive("PIR", livePIR); break;
    case 'u': runLive("bumpers", liveBumpers); break;
    case 'o': runLive("sonar", liveSonar); break;
    case 'f': runLive("lasers", liveLasers); break;
    case 'c': runLive("encoders", liveEncoders); break;
    case 't': runLive("touch", liveTouch); break;
    case 'a': runAllOnce(); break;
    case 'x': allStop(); break;
    case 'h': break;
    default: return;
  }
  stopFlag = false;
  line(); Serial.println("done."); help();
}
