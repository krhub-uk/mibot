// =============================================================
// tb_ledstrip_v1.0.ino | miBot LED strip tester: check a WS2812 chain before it's glued shut
// Board: ESP32-S3-DevKitC-1 N16R8, Arduino core 3.x
// Library: Adafruit NeoPixel (Adafruit Industries)
// Date: 2026-12-02 Result: PASS 2026-12-02, spoiler 16 LEDs on the reference build
// Wiring (bench): ESP 47 -> 330R -> DIN of the spoiler FRONT stick | 5V -> 5V | GND -> GND
//                 front stick DOUT -> rear stick DIN (the link inside the spoiler)
// Serial 115200: a auto | c count | r colours | s sticks | w wiggle | 1-16 one LED | +/- brighter | h help
// Default is the spoiler on its own: 16 LEDs, shown with the miBot numbers 9-24.
// =============================================================

#include <Adafruit_NeoPixel.h>

// ------------------- SETTINGS: change these -------------------
#define PIN_LED 47
const int NUM_LEDS = 16;       // spoiler only = 16 | whole chain (bumper + spoiler) = 24
const int FIRST_NO = 9;        // miBot number of the first LED tested (spoiler = 9, whole chain = 1)
const int STICK = 8;           // LEDs per stick
int brightness = 40;           // 0-255; 40 matches miBot OS
const int STEP_MS = 400;       // how long each LED stays lit in the count test
// ------------- Don't change anything below this line -----------

Adafruit_NeoPixel strip(NUM_LEDS, PIN_LED, NEO_GRB + NEO_KHZ800);

char mode = 'a';               // a auto, w wiggle, n single LED
int single = -1;

const char* stickName(int i) {
  int no = FIRST_NO + i;
  if (no <= 8) return "bumper";
  if (no <= 16) return "spoiler front";
  return "spoiler rear";
}

void show(uint32_t col) { strip.fill(col); strip.show(); }

void countTest() {
  Serial.println("\nCOUNT: white dot walks the chain. Where it stops, the fault is just before that LED.");
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.clear();
    strip.setPixelColor(i, strip.Color(255, 255, 255));
    strip.show();
    Serial.printf("  LED %2d  (%s %d)\n", FIRST_NO + i, stickName(i), i % STICK + 1);
    delay(STEP_MS);
    if (Serial.available()) return;
  }
  Serial.printf("PASS? if all %d lit in order, data runs end to end\n", NUM_LEDS);
}

void colourTest() {
  Serial.println("\nCOLOURS: every LED should match. A dead colour on one LED = bad LED or joint.");
  const char* names[] = {"RED", "GREEN", "BLUE", "WHITE"};
  uint32_t cols[] = {strip.Color(255, 0, 0), strip.Color(0, 255, 0), strip.Color(0, 0, 255), strip.Color(255, 255, 255)};
  for (int k = 0; k < 4; k++) {
    Serial.printf("  all %s\n", names[k]);
    show(cols[k]);
    delay(1500);
    if (Serial.available()) return;
  }
  Serial.println("  red and green swapped everywhere? change NEO_GRB to NEO_RGB");
}

void stickTest() {
  Serial.println("\nSTICKS: each stick its own colour, so you can see which is which.");
  for (int i = 0; i < NUM_LEDS; i++) {
    int no = FIRST_NO + i;
    uint32_t c = no <= 8 ? strip.Color(255, 120, 0) : no <= 16 ? strip.Color(0, 255, 0) : strip.Color(0, 0, 255);
    strip.setPixelColor(i, c);
  }
  strip.show();
  Serial.println("  bumper = orange | spoiler front = green | spoiler rear = blue");
  delay(3000);
}

void help() {
  Serial.println("\nCommands: a auto loop | c count | r colours | s sticks | w wiggle (steady white,");
  Serial.println("flex the wires and watch for flicker) | 1-16 light one LED | + / - brightness | h help");
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== tb_ledstrip_v1.0 : miBot LED strip tester ===");
  strip.begin();
  strip.setBrightness(brightness);
  strip.clear();
  strip.show();
  Serial.printf("PASS: strip started on GPIO %d, %d LEDs (miBot %d-%d), brightness %d\n",
                PIN_LED, NUM_LEDS, FIRST_NO, FIRST_NO + NUM_LEDS - 1, brightness);
  help();
}

void loop() {
  if (Serial.available()) {
    String in = Serial.readStringUntil('\n');
    in.trim();
    int n = in.toInt();
    if (n >= 1 && n <= NUM_LEDS) {
      mode = 'n'; single = n - 1;
      strip.clear(); strip.setPixelColor(single, strip.Color(255, 255, 255)); strip.show();
      Serial.printf("LED %d only (%s %d)\n", FIRST_NO + single, stickName(single), single % STICK + 1);
    } else if (in == "c") { countTest(); }
    else if (in == "r") { colourTest(); }
    else if (in == "s") { stickTest(); }
    else if (in == "w") { mode = 'w'; show(strip.Color(255, 255, 255)); Serial.println("WIGGLE: steady white. Flex each joint; any flicker or blackout = bad joint there."); }
    else if (in == "a") { mode = 'a'; Serial.println("auto loop"); }
    else if (in == "+") { brightness = min(255, brightness + 20); strip.setBrightness(brightness); strip.show(); Serial.printf("brightness %d\n", brightness); }
    else if (in == "-") { brightness = max(5, brightness - 20); strip.setBrightness(brightness); strip.show(); Serial.printf("brightness %d\n", brightness); }
    else if (in == "h") { help(); }
  }

  if (mode == 'a') {
    countTest();
    if (!Serial.available()) colourTest();
    if (!Serial.available()) stickTest();
  }
}
