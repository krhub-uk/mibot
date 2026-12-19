/*
  tb_i2c_scan_v1.0.ino  —  Test bench: miBot I2C roll-call (bring-up, one JST at a time)
  ------------------------------------------------------------------------------------
  Part:        miBot board A + B, all I2C devices
  Board:       ESP32-S3-DevKitC-1 N16R8 (miBot pin map: SDA 41, SCL 42)
  Toolchain:   Arduino IDE, ESP32 core 3.x, no extra libraries
  Port:        Use the "COM" (UART) USB port, with Tools > USB CDC On Boot: Disabled.
               miBot's screen uses GPIO 19/20, which are the "USB" port's data pins,
               so from now on miBot is always programmed and monitored via COM.
  Date:        2026-12-16
  Result:      PENDING

  What it does
  Scans the bus every 3 seconds and names every address it finds, so you can plug in one
  JST at a time and watch the list grow. Nothing else is driven: safe with anything plugged.

  Expected, fully built (six devices, seven addresses with both lasers):
    0x20 MCP23017 (sensors, bumpers, laser XSHUTs)    0x29 VL53L0X laser (default address)
    0x30 VL53L0X laser (2nd one, after firmware moves it; on a bare scan both sit at 0x29,
         so only ONE 0x29 shows until the firmware separates them: normal)
    0x36 MAX17048 battery gauge                       0x40 PCA9685 servo/motor board
    0x68 MPU6050 (via the PCA's far-end header)       0x70 PCA9685 "all call" (normal, ignore)

  Serial 115200. No commands: just watch.
*/

#include <Wire.h>

#define PIN_SDA 41
#define PIN_SCL 42

const char* nameOf(uint8_t a) {
  switch (a) {
    case 0x20: return "MCP23017 expander (board B)";
    case 0x29: return "VL53L0X laser (default address)";
    case 0x30: return "VL53L0X laser (moved)";
    case 0x36: return "MAX17048 battery gauge (J17)";
    case 0x40: return "PCA9685 servo/motor board (J1)";
    case 0x68: return "MPU6050 motion sensor (off the PCA)";
    case 0x69: return "MPU6050 with AD0 high (fine, note it)";
    case 0x70: return "PCA9685 all-call (normal, ignore)";
    default:   return "?? unexpected: check what you just plugged in";
  }
}

int lastCount = -1;

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== tb_i2c_scan_v1.0 : miBot I2C roll-call (SDA 41, SCL 42) ===");
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  Wire.setTimeOut(50);
}

void loop() {
  int count = 0;
  String line = "";
  for (uint8_t a = 0x08; a < 0x78; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      count++;
      line += "  0x" + String(a < 16 ? "0" : "") + String(a, HEX) + "  " + nameOf(a) + "\n";
    }
  }
  if (count != lastCount) {                       // only print when something changes
    Serial.printf("\n[%lu s] %d device%s found:\n", millis() / 1000, count, count == 1 ? "" : "s");
    if (count == 0) Serial.println("  none yet (OK with nothing plugged in; if the MCP is in, check SDA/SCL and 3V3)");
    else Serial.print(line);
    lastCount = count;
  } else {
    Serial.print(".");
  }
  delay(3000);
}
