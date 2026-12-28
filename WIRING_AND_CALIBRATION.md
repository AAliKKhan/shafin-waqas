# Automatic Street/Room Light Controller — Wiring & Calibration

**Hardware used:** ESP32 DevKit V1 (30-pin) · bare 2-pin LDR · 10 kΩ resistor (brown-black-orange-gold) · 1-channel 5 V relay module (SRD-05VDC-SL-C) · LED · 220–330 Ω resistor · 5 V supply · breadboard · jumper wires · Micro-USB data cable

> **One part still to buy:** a 220–330 Ω resistor for the LED. A 10 kΩ in series with an LED gives ~0.3 mA — too dim to see. (Or use a 5 V LED module that already has a resistor built in.)

---

## 1. Wiring

### LDR voltage divider (sensing)
| From | To |
|---|---|
| 3V3 | LDR leg 1 |
| LDR leg 2 | **GPIO 34** + one end of the 10 kΩ resistor |
| 10 kΩ other end | GND |

- Bright light → LDR resistance drops → GPIO34 voltage rises → **ADC value is HIGH**
- Darkness → LDR resistance rises → GPIO34 voltage falls → **ADC value is LOW**
- Therefore in the code: `HIGHER_VALUE_MEANS_DARK = false`

### Relay module (switching)
| Relay pin | To |
|---|---|
| VCC | VIN (5 V) — or the external 5 V supply + |
| GND | GND |
| IN | GPIO 26 |

- Blue 1-channel module is **active-LOW** → `RELAY_ACTIVE_LOW = true` (relay ON = IN LOW)
- Uses normally-open contacts `COM` / `NO` (off while the coil is unpowered)

### LED test load (low-voltage, safe)
| From | To |
|---|---|
| 5 V + | Relay COM |
| Relay NO | LED anode (long leg) |
| LED cathode (short leg) | 220–330 Ω resistor → 5 V − / GND |
| 5 V − | ESP32 GND (**common ground — required**) |

> ⚠️ All mains work (220 V bulb) comes later and only with power unplugged: `L → COM`, `NO → bulb`, `bulb → N`, in a bulb holder, insulated joints, enclosed board. The LED load already proves the controller works.

---

## 2. Arduino IDE setup

1. Install **Arduino IDE 2.x**.
2. File → Preferences → *Additional boards manager URLs*:
   `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
3. Boards Manager → search **esp32** → install **esp32 by Espressif Systems** (includes `BluetoothSerial.h`; no extra libraries).
4. Open `automatic_light_esp32/automatic_light_esp32.ino`.
5. Tools → Board → **DOIT ESP32 DEVKIT V1** · Upload Speed → **115200** · Tools → Port → your COM port.
   - No COM port? Install **CP210x** or **CH340** driver depending on the small USB chip near the port.
   - Upload stalls at "Connecting…"? Hold the **BOOT** button 1–2 s, then release.

---

## 3. Calibrate the LDR threshold

1. Open **Serial Monitor** at **115200 baud** (or connect the phone app, below). A line like this arrives every second:
   `Light:OFF | Mode:AUTO | LDR:3150 | Threshold:1800`
2. Note the **LDR** value in normal room light → e.g. `3150`
3. Cover the LDR completely (dark) → note the value → e.g. `420`
4. Set `DARK_THRESHOLD` halfway between them → `(3150 + 420) / 2 ≈ 1785`
   - Either edit `int DARK_THRESHOLD = 1800;` in the code and re-upload,
   - **or** send `THRESH 1785` from the phone / serial monitor (no re-upload needed).
5. Auto mode now switches ON when the reading falls more than `HYSTERESIS` (150) below the threshold, and OFF when it rises more than 150 above it — that gap prevents relay chatter at dusk.

**Sanity check:** your light reading must be *bigger* than your dark reading. If it's the opposite, your divider is wired the other way round → either swap the resistor and LDR positions or set `HIGHER_VALUE_MEANS_DARK = true`.

**Relay inverted?** (light turns ON in bright, OFF in dark) → set `RELAY_ACTIVE_LOW = false` and re-upload.

---

## 4. Pair the phone (Android)

1. Install **Serial Bluetooth Terminal** (Play Store).
2. Power the ESP32. Phone → Bluetooth → pair with **ESP32_Light** (PIN `1234` or `0000` if asked).
3. Open the app → Devices → **ESP32_Light** → Connect.
4. You should see the status line every second. Send these commands (with newline):

| Command | Effect |
|---|---|
| `AUTO` | Back to LDR automatic control |
| `ON` | Manual override — light ON |
| `OFF` | Manual override — light OFF |
| `STATUS` | Reply with light, mode, LDR value, threshold |
| `THRESH 1785` | Change dusk threshold live |
| `HELP` | List commands |

Same commands also work in the Arduino Serial Monitor (USB).

---

## 5. Test sequence

1. USB only (no other power). Upload sketch.
2. Serial Monitor at 115200 → confirm status lines and LDR changes when you cover the sensor.
3. Set threshold (section 3).
4. Cover LDR → relay clicks, LED turns ON. Uncover → LED OFF.
5. Pass your hand slowly over the sensor → relay switches once, no rapid chatter (hysteresis working).
6. Pair phone → send `ON`, `OFF`, `AUTO`, `STATUS` → confirm each reply.
7. Optional: take photos / a short video of the working demo for your report.

---

## 6. Troubleshooting

| Symptom | Fix |
|---|---|
| `Sketch too big` / upload error | Hold BOOT 1–2 s when "Connecting…" appears; check cable is data-capable |
| No COM port | Install CP210x / CH340 driver; try another USB cable/port |
| LDR value never changes | Check divider wiring and that the resistor is really 10 kΩ; LDR into GPIO34 (not 32/33) |
| LED never lights | Check LED polarity (long leg = anode), series resistor value, COM/NO terminals, common ground |
| Relay clicks opposite to expected | `RELAY_ACTIVE_LOW = false` (or module H/L trigger jumper) |
| Relay switches on/off rapidly | Increase `HYSTERESIS`, move LDR away from the LED/relay so it doesn't see its own light |
| Phone can't find ESP32_Light | ESP32 must be powered; Classic Bluetooth (not BLE) — use Android app; re-pair after re-upload |
| Auto mode turns light off in dark | `HIGHER_VALUE_MEANS_DARK` is wrong for your divider orientation — flip it |
