# Car Companion

A cute companion that lives on the car dashboard and reacts to the way you drive.

## Firmware

`firmware/CarCompanion/CarCompanion.ino` is the Arduino sketch; the face is drawn procedurally, in colour, by `CarFace.h` next to it, and `FaceScreen.h` sends the frames to the display.

- Board: Seeed XIAO ESP32
- Display: 1.28" round 240x240 colour TFT, GC9A01 driver, SPI
- Sensor: GY-85 (only the ADXL345 accelerometer is used so far)
- Libraries: Adafruit GC9A01A, Adafruit GFX, an ADXL345 library providing `getAcceleration(double*)` (Seeed Grove ADXL345)

### Wiring

| Display | XIAO |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| SCL (SPI clock) | D8 |
| SDA (SPI data) | D10 |
| CS | D1 |
| DC | D2 |
| RST | D3 |

The GY-85 stays on I2C: SDA to D4, SCL to D5, plus 3V3 and GND. If the face shows upside down, change `TFT_ROTATION` in the sketch.
