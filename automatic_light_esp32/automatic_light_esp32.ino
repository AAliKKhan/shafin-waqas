/*
 * ============================================================================
 *  Automatic Street/Room Light Controller
 *  ESP32 DevKit V1 (ESP-WROOM-32) + bare LDR + 10k divider
 *  + 1-channel 5V relay module (SRD-05VDC-SL-C) + LED test load
 * ============================================================================
 *
 *  Assignment features implemented:
 *    1. LDR dusk sensing on ADC pin GPIO34 (12-bit, 0..4095)
 *    2. Dusk threshold with HYSTERESIS (two setpoints -> no relay chatter)
 *    3. Serial Bluetooth override from a phone: AUTO / ON / OFF
 *       (uses the ESP32's built-in Bluetooth Classic SPP - no HC-05 needed)
 *    4. Calibration feedback: live LDR value streamed over Bluetooth + USB
 *
 *  Wiring (full details in WIRING_AND_CALIBRATION.md):
 *    3V3 -> LDR -> GPIO34 -> 10k -> GND        (bright = HIGH, dark = LOW)
 *    Relay VCC -> 5V (VIN), GND -> GND, IN -> GPIO26   (module is active-LOW)
 *    Relay COM -> 5V+, NO -> LED anode -> 220-330R -> GND
 *    (All grounds of the 5V load supply and the ESP32 must be joined.)
 *
 *  Board: DOIT ESP32 DEVKIT V1   |  Upload speed: 115200
 *  Phone: Android "Serial Bluetooth Terminal" app -> pair with ESP32_Light
 * ============================================================================
 */

#include <BluetoothSerial.h>

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error "Bluetooth Classic is not enabled for this board. Use an ESP32 with BT Classic (ESP-WROOM-32)."
#endif

BluetoothSerial SerialBT;

// ------------------------- User settings ------------------------------------
const int  LDR_PIN   = 34;   // ADC1, input-only pin - perfect for analog sensor
const int  RELAY_PIN = 26;   // Relay module IN pin

const bool RELAY_ACTIVE_LOW = true;   // Blue 5V relay modules: LOW = relay ON
                                      // If relay works inverted, set to false

const bool HIGHER_VALUE_MEANS_DARK = false; // Our divider: LDR to 3V3, 10k to GND
                                            // -> bright = HIGH value, dark = LOW value

int  DARK_THRESHOLD = 1800;  // ADC value at which it is "dusk".
                             // CALIBRATE: halfway between your bright & dark readings
const int HYSTERESIS = 150;  // Relay ON only below/above threshold by this much

const char BT_NAME[] = "ESP32_Light";  // Name shown in phone Bluetooth list

// ------------------------- State --------------------------------------------
bool autoMode   = true;      // true = LDR controls relay, false = manual ON/OFF
bool lightState = false;     // true = light ON (relay energised)
int  ldrValue   = 0;

unsigned long lastRead   = 0;
unsigned long lastStatus = 0;

String btBuffer  = "";
String usbBuffer = "";

// ------------------------- Output helpers -----------------------------------
// Prints to USB serial always, and to Bluetooth only if a phone is connected.
void reply(const String &msg) {
  Serial.println(msg);
  if (SerialBT.hasClient()) SerialBT.println(msg);
}

String statusLine() {
  String s = "Light:";
  s += lightState ? "ON" : "OFF";
  s += " | Mode:";
  s += autoMode ? "AUTO" : "MANUAL";
  s += " | LDR:";
  s += String(ldrValue);
  s += " | Threshold:";
  s += String(DARK_THRESHOLD);
  return s;
}

// ------------------------- Relay control ------------------------------------
void setRelay(bool on) {
  lightState = on;
  digitalWrite(RELAY_PIN,
               RELAY_ACTIVE_LOW ? (on ? LOW : HIGH)
                                : (on ? HIGH : LOW));
}

// ------------------------- Automatic (hysteresis) logic ---------------------
void applyAuto() {
  if (HIGHER_VALUE_MEANS_DARK) {
    // Dark -> bigger number
    if (!lightState && ldrValue > DARK_THRESHOLD + HYSTERESIS)      setRelay(true);
    else if (lightState && ldrValue < DARK_THRESHOLD - HYSTERESIS)  setRelay(false);
  } else {
    // Dark -> smaller number (our wiring)
    if (!lightState && ldrValue < DARK_THRESHOLD - HYSTERESIS)      setRelay(true);
    else if (lightState && ldrValue > DARK_THRESHOLD + HYSTERESIS)  setRelay(false);
  }
}

// ------------------------- Bluetooth / USB commands -------------------------
void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;

  if (cmd == "AUTO") {
    autoMode = true;
    applyAuto();                       // react immediately
    reply("OK: AUTO mode - LDR controls the light");
  } else if (cmd == "ON") {
    autoMode = false;
    setRelay(true);
    reply("OK: MANUAL ON");
  } else if (cmd == "OFF") {
    autoMode = false;
    setRelay(false);
    reply("OK: MANUAL OFF");
  } else if (cmd == "STATUS") {
    reply(statusLine());
  } else if (cmd.startsWith("THRESH")) {
    // Optional convenience: THRESH 1800  -> set threshold without re-upload
    int v = cmd.substring(6).toInt();
    v = constrain(v, 0, 4095);
    DARK_THRESHOLD = v;
    reply("OK: Threshold = " + String(DARK_THRESHOLD));
  } else if (cmd == "HELP") {
    reply("Commands: AUTO | ON | OFF | STATUS | THRESH <0-4095> | HELP");
  } else {
    reply("Unknown '" + cmd + "'. Send AUTO, ON, OFF, STATUS, THRESH <n> or HELP");
  }
}

void pollCommands(Stream &port, String &buf) {
  while (port.available()) {
    char c = (char)port.read();
    if (c == '\n' || c == '\r') {
      if (buf.length() > 0) {
        handleCommand(buf);
        buf = "";
      }
    } else if (buf.length() < 40) {
      buf += c;
    }
  }
}

// ------------------------- Setup --------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);                     // start with light OFF

  SerialBT.begin(BT_NAME);
  delay(200);

  ldrValue = analogRead(LDR_PIN);

  Serial.println();
  Serial.println("=== Automatic Street/Room Light Controller ===");
  Serial.print("Bluetooth device : ");
  Serial.println(BT_NAME);
  Serial.print("Startup LDR value: ");
  Serial.println(ldrValue);
  reply("Ready. Send AUTO, ON, OFF, STATUS, THRESH <n> or HELP");
  reply(statusLine());
}

// ------------------------- Main loop ----------------------------------------
void loop() {
  unsigned long now = millis();

  // Sample the LDR every 100 ms and act on it in AUTO mode
  if (now - lastRead >= 100) {
    lastRead = now;
    ldrValue = analogRead(LDR_PIN);
    if (autoMode) applyAuto();
  }

  // Read commands from phone (Bluetooth) and PC (USB serial)
  pollCommands(SerialBT, btBuffer);
  pollCommands(Serial, usbBuffer);

  // Stream status (live LDR value) once per second for calibration / feedback
  if (now - lastStatus >= 1000) {
    lastStatus = now;
    reply(statusLine());
  }
}
