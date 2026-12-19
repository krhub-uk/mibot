// =============================================================
//  tb_screen_mibot_v1.4.ino  |  miBot screen on board V1.7.5 (camera-safe pins)
//  v1.4 (17 Dec): SCK 39, MOSI 40 (11/12 are camera pins), CS -1 (10 is a camera pin too).
//  v1.3 (17 Dec): identical to the version that passed in miBot with RES on GPIO 8 / BLK on 13,
//  except RES is pulsed by MCP23017 GPA7 with the same timing the library uses (high 100 ms,
//  low 100 ms, high 200 ms) just before tft.init, and BLK is MCP GPB7 (on/off only).
//  Wiring back to normal: remove the jumpers from GPIO 8 and 13; RES/BLK via J16 as built.
//  Board:      ESP32-S3-DevKitC-1 N16R8, Arduino core 3.x
//  Libraries:  Adafruit ST7735 and ST7789 Library + Adafruit GFX (Adafruit Industries)
//  Date:       2026-11-21    Result: PENDING
//  Wiring:     VCC 3V3, GND, SCL 12, SDA 11, RES 8, DC 9, CS 10, BLK 13
//  Serial 115200: b bars | t text | f face | l backlight | r rotate | i invert | a all
// =============================================================

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Wire.h>

// ------------------- SETTINGS: change these -------------------
#define PIN_SCK   39
#define PIN_MOSI  40
#define PIN_CS    -1               // CS tied to GND at the screen
#define PIN_DC     2
#define PIN_RST   -1               // reset done through the MCP below
#define MCP      0x20
#define I2C_SDA    41
#define I2C_SCL    42
#define SPI_HZ    40000000        // drop to 20000000 if you see speckles
#define ROTATION  1               // 1 = landscape (Project X), 0 = portrait
#define SPI_MODE_USED SPI_MODE3   // try SPI_MODE3 if the screen stays blank
// ------------- Don't change anything below this line -----------

Adafruit_ST7789 tft(&SPI, PIN_CS, PIN_DC, PIN_RST);
int rotation = ROTATION;
bool inverted = true;

uint8_t olatA = 0x80, olatB = 0x00;
void mcpWrite(uint8_t reg, uint8_t v) { Wire.beginTransmission(MCP); Wire.write(reg); Wire.write(v); Wire.endTransmission(); }
void resPin(bool h) { if (h) olatA |= 0x80; else olatA &= ~0x80; mcpWrite(0x14, olatA); }   // GPA7
void backlight(int level) { if (level > 0) olatB |= 0x80; else olatB &= ~0x80; mcpWrite(0x15, olatB); }   // GPB7, on/off

void testBars() {
  Serial.println("BARS: white, yellow, cyan, green, magenta, red, blue, black (left to right)");
  const uint16_t c[] = {ST77XX_WHITE, ST77XX_YELLOW, ST77XX_CYAN, ST77XX_GREEN,
                        ST77XX_MAGENTA, ST77XX_RED, ST77XX_BLUE, ST77XX_BLACK};
  int w = tft.width() / 8;
  for (int i = 0; i < 8; i++) tft.fillRect(i * w, 0, w + 1, tft.height(), c[i]);
  Serial.println("LOOK: colours in that order = PASS. Red/blue swapped or negative colours: tell Claude, or press i.");
}

void testText() {
  Serial.println("TEXT: four sizes");
  tft.fillScreen(ST77XX_BLACK);
  tft.setCursor(8, 8);
  for (int s = 1; s <= 4; s++) {
    tft.setTextSize(s);
    tft.setTextColor(s % 2 ? ST77XX_WHITE : ST77XX_CYAN);
    tft.printf("Hello mi Bot (%d)\n", s);
  }
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_YELLOW);
  tft.printf("\n%d x %d", tft.width(), tft.height());
  Serial.println("LOOK: sharp text, no garbled lines = PASS");
}

// Two eyes; open = 0.0 shut .. 1.0 open
void drawEyes(float open) {
  int cx = tft.width() / 2, cy = tft.height() / 2 - 20;
  int ew = 60, eh = 80, h = max(6, (int)(eh * open));
  tft.fillRect(cx - 110, cy - eh / 2, 220, eh, ST77XX_BLACK);
  tft.fillRoundRect(cx - 90, cy - h / 2, ew, h, 18, ST77XX_CYAN);
  tft.fillRoundRect(cx + 30, cy - h / 2, ew, h, 18, ST77XX_CYAN);
}

void testFace() {
  Serial.println("FACE: eyes + smile, blinks 3 times");
  tft.fillScreen(ST77XX_BLACK);
  int cx = tft.width() / 2, my = tft.height() / 2 + 50;
  tft.fillCircle(cx, my, 34, ST77XX_CYAN);
  tft.fillCircle(cx, my - 12, 34, ST77XX_BLACK);   // cut the top off = smile
  drawEyes(1.0);
  for (int b = 0; b < 3; b++) {
    delay(900);
    for (float o = 1.0; o >= 0; o -= 0.25) { drawEyes(o); delay(15); }
    for (float o = 0.0; o <= 1.0; o += 0.25) { drawEyes(o); delay(15); }
  }
  Serial.println("LOOK: smooth blink, no tearing = PASS");
}

void testBacklight() {
  Serial.println("BACKLIGHT: fading down and back up");
  for (int l = 255; l >= 0; l -= 5) { backlight(l); delay(15); }
  delay(300);
  for (int l = 0; l <= 255; l += 5) { backlight(l); delay(15); }
  Serial.println("LOOK: screen went dark and came back = PASS (MCP backlight is on/off only).");
}

void help() {
  Serial.println("\nCommands: b bars | t text | f face | l backlight | r rotate | i invert | a all");
}

void setup() {
  
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== tb_st7789_v1.0 : 2 inch ST7789 240x320 ===");

  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  Wire.beginTransmission(MCP);
  if (Wire.endTransmission() != 0) { Serial.println("FAIL: no MCP23017 at 0x20"); while (true) delay(1000); }
  mcpWrite(0x14, olatA); mcpWrite(0x15, olatB);   // RES high, backlight off
  mcpWrite(0x00, 0x7F); mcpWrite(0x01, 0x7F);     // GPA7 + GPB7 outputs
  backlight(255);
  Serial.println("PASS: MCP found, backlight on via GPB7");

  SPI.begin(PIN_SCK, -1, PIN_MOSI, PIN_CS);
  resPin(true);  delay(100);                       // same reset timing as the library
  resPin(false); delay(100);
  resPin(true);  delay(200);
  Serial.println("RES pulsed via MCP GPA7");
  tft.init(240, 320, SPI_MODE_USED);
  tft.setSPISpeed(SPI_HZ);
  tft.setRotation(rotation);
  Serial.printf("PASS: screen started, %d x %d, rotation %d\n", tft.width(), tft.height(), rotation);

  unsigned long t0 = millis();
  tft.fillScreen(ST77XX_RED);
  tft.fillScreen(ST77XX_GREEN);
  tft.fillScreen(ST77XX_BLUE);
  unsigned long per = (millis() - t0) / 3;
  Serial.printf("%s: full-screen fill takes %lu ms (good is under 60)\n", per < 60 ? "PASS" : "SLOW", per);
  Serial.println("LOOK: you saw red, green, then blue flash?");

  testBars();
  help();
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  while (Serial.available()) Serial.read();
  switch (c) {
    case 'b': testBars(); break;
    case 't': testText(); break;
    case 'f': testFace(); break;
    case 'l': testBacklight(); break;
    case 'r': rotation = (rotation + 1) % 4; tft.setRotation(rotation);
              Serial.printf("rotation %d\n", rotation); testBars(); break;
    case 'i': inverted = !inverted; tft.invertDisplay(inverted);
              Serial.printf("invert %s\n", inverted ? "on" : "off"); break;
    case 'a': testBars(); delay(2000); testText(); delay(2000); testFace(); testBacklight(); break;
    default: return;
  }
  help();
}