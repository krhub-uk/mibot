/*
  tb_touch_v1.0.ino  —  Test bench: TTP223 touch pad gestures + raw copper pad sizing
  ---------------------------------------------------------------------------------
  Part:        TTP223 touch module (the 4-07 type), copper tape pads, sheets of material
  Board:       ESP32-S3-DevKitC-1 N16R8 (keep GPIO 35/36/37 free; onboard RGB LED)
  Toolchain:   Arduino IDE, ESP32 core 3.x, no extra libraries
               Tools > USB CDC On Boot: Enabled (when plugged into the "USB" port)
  Date:        2026-12-13
  Result:      PENDING

  What it shows
  The TTP223 only says TOUCHED or NOT TOUCHED. Everything else (pet, scratch, tap, hold)
  is worked out from TIMING: how long each touch lasts and how many come in a burst.
    TAP      one short touch (< 250 ms)                       -> white blink
    DOUBLE   two short touches                                 -> two white blinks
    PET      one or more slow strokes (250 ms .. 2 s each)     -> purple breathing (purr)
    SCRATCH  3+ quick touches in a burst (each < 250 ms)       -> green flicker (eyes roll back)
    HOLD     touch held longer than 2 s                        -> warm orange while held
  Both outputs together: the LED shows the mood (what miBot would feel); the Serial Monitor
  shows the numbers (durations, counts), so you can learn and tune the thresholds below.
  While a finger is on the pad, the LED glows dim cyan = "contact seen".

  Wiring  (3V3 only, never 5V)
  TTP223 VCC -> GPIO 17   (powered from a pin so the sketch can re-calibrate it: command c)
  TTP223 GND -> GND
  TTP223 I/O -> GPIO 16   (module default: momentary, HIGH when touched; leave pads A and B open)
  Raw pad    -> GPIO 1    (optional: a wire straight to a copper tape pad, NO module. Uses the
                           ESP32-S3's own touch sensor so you see a NUMBER, not just on/off)
  Onboard RGB LED is used for the moods (GPIO 48 on DevKitC v1.0, 38 on v1.1: auto via RGB_BUILTIN)

  Serial 115200 commands (type a letter, press Enter):
    m = name the material in front, e.g. "3mm PLA"   r = reliability: 20 taps in 20 s
    w = raw copper pad readout 8 s (margin %)         c = re-calibrate (hands OFF the pads)
    e = toggle edge log (every on/off with ms)        s = summary of all results
    h = help                                          (gestures are always live)

  How to run the experiments
  1. Material thickness: stick the TTP223 (its own pad, or a copper pad soldered to it) behind
     a sheet. Press c with hands off, then m to name it, then r. Repeat for each thickness.
     A sheet the TTP223 still hits 19-20/20 on is safe; below ~17/20 it will feel unreliable.
  2. Pad size (1 cm circle vs a palm-size patch): wire each copper pad in turn to GPIO 1,
     same material in front, press c (hands off), then w and stroke/press the pad.
     Margin = how far your touch lifts the reading above "untouched". Rough guide:
     > 30% solid, 10-30% works but touchy, < 10% unreliable. Bigger pads lift it more and
     catch a whole hand stroking (better for PET), but also pick up hovering hands and damp air.
  3. Gestures: stroke slowly (pet), scratch quickly with a fingernail (scratch), tap, hold.
     Watch the LED and the durations; nudge the thresholds below until it reads you right.
  Note: the TTP223 needs ~60-220 ms to react, so very fast scratches can merge into one longer
  touch (it reads as PET). If that happens, scratch a little slower or lower TAP_MAX.
  Tips: the TTP223 calibrates itself at power-up, so keep hands off for a second after c or
  a reset. Keep pads ~3 cm from the ESP32's antenna end. Short pad leads, or it gets twitchy.
*/

#include <Arduino.h>

#define PIN_TTP_OUT  16
#define PIN_TTP_VCC  17
#define PIN_RAW_PAD  1          // ESP32-S3 touch-capable pin (GPIO 1..14)
#ifdef RGB_BUILTIN
  #define PIN_RGB RGB_BUILTIN
#else
  #define PIN_RGB 48
#endif
#define LED_MAX 60              // onboard LED is very bright; 0..255

// ---- gesture thresholds (tune these) ----
const uint32_t DEBOUNCE_MS = 15;
const uint32_t TAP_MAX     = 250;   // shorter than this = tap / scratch flick
const uint32_t HOLD_MS     = 2000;  // longer than this = hold
const uint32_t GAP_MS      = 450;   // this long untouched = the burst is over, classify it
const int      MAX_TOUCH   = 24;

// ---- state ----
bool rawState = false, state = false, holdFired = false, edgeLog = false;
uint32_t lastFlip = 0, pressStart = 0, lastRelease = 0;
uint32_t durs[MAX_TOUCH]; int nTouch = 0;
uint32_t padBase = 0;
String material = "(unnamed)";
String results[30]; int nResults = 0;

enum Fx { FX_NONE, FX_TAP, FX_DOUBLE, FX_PET, FX_SCRATCH, FX_HOLD };
Fx fx = FX_NONE; uint32_t fxStart = 0;

// ---------- LED ----------
void led(uint8_t r, uint8_t g, uint8_t b) {
  rgbLedWrite(PIN_RGB, r * LED_MAX / 255, g * LED_MAX / 255, b * LED_MAX / 255);
}
void startFx(Fx f) { fx = f; fxStart = millis(); }

void updateLed() {
  uint32_t t = millis() - fxStart;
  switch (fx) {
    case FX_TAP:     if (t < 120) led(255, 255, 255); else fx = FX_NONE; break;
    case FX_DOUBLE:  if (t < 120 || (t > 240 && t < 360)) led(255, 255, 255);
                     else if (t >= 360) fx = FX_NONE; else led(0, 0, 0); break;
    case FX_PET: {   // slow purr: 3 breaths over 4.5 s
      if (t > 4500) { fx = FX_NONE; break; }
      float b = (1 - cosf(2 * PI * t / 1500.0f)) / 2;
      led(160 * b, 40 * b, 255 * b); break; }
    case FX_SCRATCH: // fast twitchy flicker, eyes rolling back
      if (t > 1200) { fx = FX_NONE; break; }
      if ((t / 60) % 2) led(40, 255, 60); else led(255, 255, 255); break;
    case FX_HOLD:    led(255, 110, 20); break;
    default: break;
  }
  if (fx == FX_NONE) { if (state) led(0, 90, 90); else led(0, 0, 0); }
}

// ---------- gestures ----------
void classify() {
  if (nTouch == 0) return;
  uint32_t sum = 0, mx = 0;
  int shortN = 0, strokeN = 0;
  for (int i = 0; i < nTouch; i++) {
    sum += durs[i]; mx = max(mx, durs[i]);
    if (durs[i] < TAP_MAX) shortN++; else if (durs[i] < HOLD_MS) strokeN++;
  }
  Serial.printf("  burst: %d touch%s, ms:", nTouch, nTouch > 1 ? "es" : "");
  for (int i = 0; i < nTouch; i++) Serial.printf(" %lu", (unsigned long)durs[i]);
  Serial.println();
  if (holdFired)                       { Serial.println("[HOLD] released"); }
  else if (nTouch >= 3 && shortN >= nTouch - 1) { Serial.printf("[SCRATCH] %d quick touches -> eyes roll back, leg twitch\n", nTouch); startFx(FX_SCRATCH); }
  else if (strokeN >= 1)               { Serial.printf("[PET] %d stroke%s, longest %lu ms -> purr\n", strokeN, strokeN > 1 ? "s" : "", (unsigned long)mx); startFx(FX_PET); }
  else if (nTouch == 1)                { Serial.println("[TAP]"); startFx(FX_TAP); }
  else if (nTouch == 2)                { Serial.println("[DOUBLE TAP]"); startFx(FX_DOUBLE); }
  else                                 { Serial.println("[UNSURE] see the durations above and tune TAP_MAX / GAP_MS"); }
  nTouch = 0; holdFired = false;
}

void pollTouch() {
  bool r = digitalRead(PIN_TTP_OUT);
  uint32_t now = millis();
  if (r != rawState) { rawState = r; lastFlip = now; }
  if (rawState != state && now - lastFlip >= DEBOUNCE_MS) {
    state = rawState;
    if (state) { pressStart = now; if (edgeLog) Serial.printf("  on  @%lu\n", (unsigned long)now); }
    else {
      uint32_t d = now - pressStart;
      lastRelease = now;
      if (nTouch < MAX_TOUCH) durs[nTouch++] = d;
      if (edgeLog) Serial.printf("  off @%lu (%lu ms)\n", (unsigned long)now, (unsigned long)d);
      if (fx == FX_HOLD) fx = FX_NONE;
    }
  }
  if (state && !holdFired && now - pressStart > HOLD_MS) {
    holdFired = true; Serial.println("[HOLD] held > 2 s -> snuggle"); startFx(FX_HOLD);
  }
  if (!state && nTouch > 0 && now - lastRelease > GAP_MS) classify();
}

// ---------- helpers ----------
String readLine(uint32_t timeoutMs) {
  String s; uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') { if (s.length()) return s; }
      else s += c;
    }
    delay(5);
  }
  return s;
}

void addResult(const String &r) {
  if (nResults < 30) results[nResults++] = r;
  Serial.println("  saved: " + r);
}

uint32_t padAverage(int n) {
  uint64_t sum = 0;
  for (int i = 0; i < n; i++) { sum += touchRead(PIN_RAW_PAD); delay(5); }
  return sum / n;
}

void recalibrate() {
  Serial.println("RE-CALIBRATE: hands OFF the pads...");
  led(40, 40, 0);
  digitalWrite(PIN_TTP_VCC, LOW); delay(300);
  digitalWrite(PIN_TTP_VCC, HIGH); delay(800);      // TTP223 learns "untouched" at power-up
  padBase = padAverage(40);
  led(0, 0, 0);
  Serial.printf("PASS: TTP223 powered (reads %s), raw pad baseline %lu\n",
                digitalRead(PIN_TTP_OUT) ? "TOUCHED - hands off and press c again" : "untouched",
                (unsigned long)padBase);
}

// ---------- tests ----------
void testReliability() {
  Serial.printf("RELIABILITY with [%s]: tap the pad 20 times, steady pace, within 20 s. GO!\n", material.c_str());
  int count = 0; bool last = false; uint32_t t0 = millis(), lastEdge = 0;
  while (millis() - t0 < 20000 && count < 40) {
    bool s = digitalRead(PIN_TTP_OUT);
    if (s && !last && millis() - lastEdge > DEBOUNCE_MS) { count++; lastEdge = millis(); Serial.printf("  %d\n", count); led(255, 255, 255); }
    if (!s && last) led(0, 0, 0);
    last = s; delay(2);
    if (Serial.available()) { while (Serial.available()) Serial.read(); break; }
  }
  led(0, 0, 0);
  int score = min(count, 20);
  Serial.printf("RESULT: %d/20 detected%s\n", count, count > 20 ? " (extra triggers = too sensitive / double counts)" : "");
  addResult(material + " | TTP223 taps " + String(score) + "/20" + (count > 20 ? String(" +") + String(count - 20) + " extra" : String("")));
  nTouch = 0;
}

void testRawPad() {
  if (padBase == 0) padBase = padAverage(40);
  Serial.printf("RAW PAD on GPIO %d with [%s]: baseline %lu. Touch / stroke the pad for 8 s...\n",
                PIN_RAW_PAD, material.c_str(), (unsigned long)padBase);
  uint32_t peak = 0, t0 = millis();
  while (millis() - t0 < 8000) {
    uint32_t v = touchRead(PIN_RAW_PAD);
    peak = max(peak, v);
    int pct = padBase ? (int)(((int64_t)v - padBase) * 100 / (int64_t)padBase) : 0;
    Serial.printf("  %8lu  %+4d%%  ", (unsigned long)v, pct);
    for (int i = 0; i < constrain(pct, 0, 60); i += 2) Serial.print('#');
    Serial.println();
    led(0, 0, constrain(pct * 4, 0, 255));
    delay(250);
  }
  led(0, 0, 0);
  int margin = padBase ? (int)(((int64_t)peak - padBase) * 100 / (int64_t)padBase) : 0;
  const char *verdict = margin > 30 ? "solid" : margin >= 10 ? "works, but touchy" : "unreliable";
  Serial.printf("RESULT: peak %lu, margin %d%% -> %s\n", (unsigned long)peak, margin, verdict);
  Serial.println("  (name the pad size in the material label, e.g. \"3mm PLA, 1cm disc\")");
  addResult(material + " | raw pad margin " + String(margin) + "% (" + verdict + ")");
}

void summary() {
  Serial.println("SUMMARY (this session):");
  if (!nResults) Serial.println("  nothing yet: try m, then r or w");
  for (int i = 0; i < nResults; i++) Serial.printf("  %2d  %s\n", i + 1, results[i].c_str());
}

void help() {
  Serial.println("\nGestures are live: stroke slowly = PET, quick fingernail scratches = SCRATCH, tap, hold.");
  Serial.println("Commands: m material | r reliability | w raw pad | c re-calibrate | e edge log | s summary | h help");
}

// ---------- setup / loop ----------
void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== tb_touch_v1.0 : TTP223 gestures + raw copper pad ===");
  pinMode(PIN_TTP_VCC, OUTPUT);
  pinMode(PIN_TTP_OUT, INPUT_PULLDOWN);
  led(0, 0, 0);
  recalibrate();
  Serial.println("LED TEST: purple breath = PET, green flicker = SCRATCH, white = TAP, orange = HOLD");
  startFx(FX_PET);
  help();
}

void loop() {
  pollTouch();
  updateLed();
  if (Serial.available()) {
    char c = Serial.read();
    delay(20);
    if (c != 'm') while (Serial.available()) Serial.read();
    switch (c) {
      case 'm': while (Serial.available() && (Serial.peek() == '\n' || Serial.peek() == '\r')) Serial.read();
                Serial.println("Type the material / pad name and press Enter:");
                { String s = readLine(30000); s.trim(); if (s.length()) material = s; }
                Serial.println("  material = " + material); break;
      case 'r': testReliability(); break;
      case 'w': testRawPad(); break;
      case 'c': recalibrate(); break;
      case 'e': edgeLog = !edgeLog; Serial.printf("edge log %s\n", edgeLog ? "ON" : "OFF"); break;
      case 's': summary(); break;
      case 'h': help(); break;
      default: break;
    }
  }
  delay(2);
}
