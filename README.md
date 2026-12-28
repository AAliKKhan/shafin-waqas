# Automatic Street/Room Light Controller

ICT project: an ESP32-based light controller that reads ambient light with an LDR, switches a relay with hysteresis (no chatter at dusk), and accepts manual overrides over serial Bluetooth from a phone.

## Features

- LDR dusk sensing on GPIO 34 (12-bit ADC)
- Threshold with hysteresis (+/-150) around the calibrated dusk point
- Relay switching on GPIO 26 (active-LOW 5 V relay module)
- Bluetooth Classic (built-in to the ESP32) with the device name `ESP32_Light`
- Phone commands: `AUTO`, `ON`, `OFF`, `STATUS`, `THRESH <0-4095>`, `HELP`
- Live status stream every second for calibration

## Files

| File | Description |
|---|---|
| `automatic_light_esp32/automatic_light_esp32.ino` | Arduino sketch for ESP32 DevKit V1 |
| `WIRING_AND_CALIBRATION.md` | Wiring tables, IDE setup, calibration, phone pairing, troubleshooting |
| `hardwae.md` | Hardware list |
| `Automatic Street_Room Light Controller.pdf` | Assignment brief / report |
| `ESP32_Automatic_Light_Guide (1).pdf` | Reference guide |
| `WhatsApp Image ...jpeg` | Reference wiring diagram |

## Quick start

1. Install Arduino IDE 2.x and the `esp32` board package from Espressif.
2. Open `automatic_light_esp32/automatic_light_esp32.ino`.
3. Board: **DOIT ESP32 DEVKIT V1**, upload speed 115200.
4. Wire per `WIRING_AND_CALIBRATION.md` (low-voltage LED test load first).
5. Upload, open Serial Monitor at 115200, read LDR values in light and dark, and set the threshold halfway between them (`THRESH <value>` or edit `DARK_THRESHOLD`).
6. Pair an Android phone with `ESP32_Light` and use a Bluetooth serial terminal app to send commands.
