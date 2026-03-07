# Fire alarm

Flame, smoke and heat sensors that can each raise the alarm, even when another part has failed.

**[Try it in your browser](https://nodenexus.github.io/Fire-Detection-Alarm/)**

[![Fire alarm, shown in its browser demo](https://nodenexus.github.io/Fire-Detection-Alarm/preview.png)](https://nodenexus.github.io/Fire-Detection-Alarm/)

> [!WARNING]
> This is a learning project. It does not replace a certified smoke detector.

## What it does

- Sounds the alarm for a flame, for smoke, or above 57 °C.
- Ignores single blips from the flame sensor, and keeps sounding for ten seconds after the last trigger.
- Shows which sensor raised the alarm on an OLED screen.
- Works without the screen, and names any sensor that is missing.
- Chirps at start-up to prove the buzzer works.

## Parts

- ESP32 dev board
- LM393 flame sensor
- MQ-2 smoke sensor
- 10 kΩ and 20 kΩ resistor
- DHT22
- SSD1306 OLED, 128 × 64, I²C
- Active buzzer
- LED with a 220 Ω resistor

## Wiring

| Part | Pin | Board | Note |
|---|---|---|---|
| Flame sensor | D0 | GPIO5 |  |
| MQ-2 | A0 | GPIO34 | through a 10 kΩ / 20 kΩ divider |
| DHT22 | DATA | GPIO4 |  |
| OLED | SDA | GPIO21 |  |
| OLED | SCL | GPIO22 |  |
| Buzzer | + | GPIO25 |  |
| LED | + | GPIO26 |  |

MQ-2 to 5 V, everything else to 3.3 V, all grounds together.

## Build it

1. Open `FireDetectionAlarm.ino` in the Arduino IDE, choose the board **ESP32 Dev Module** and upload.
2. Let the MQ-2 warm up for a minute, note its value in clean air in the Serial Monitor (115200 baud), and set `SMOKE_ALARM_MV` about 500 higher.
3. Test it with a lighter held well away from the sensor.

Libraries, from the Arduino Library Manager: Adafruit SSD1306 2.5.18, Adafruit GFX Library 2.0.1, Adafruit BusIO 1.17.4, DHT sensor library 1.4.7, Adafruit Unified Sensor 1.2.0.

## Settings

At the top of `FireDetectionAlarm.ino`:

| Setting | Default | What it does |
|---|---|---|
| `SMOKE_ALARM_MV`, `SMOKE_CLEAR_MV` | 1200, 1000 | Smoke levels that start and end the alarm. |
| `HEAT_ALARM_C` | 57 | Where common heat detectors trip. |
| `HOLD_MS` | 10000 | How long the alarm keeps sounding after the last trigger. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- Sunlight and hot lamps can look like a flame to this sensor.

## Licence

[MIT](LICENSE)
