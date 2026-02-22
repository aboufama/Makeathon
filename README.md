# ESPHand

ESP32 DevKit v1 — WiFi arm controller with rotary encoders, accelerometer, OLED.

## Wiring — KY-040 Rotary Encoder

| KY-040 pin | ESP32 pin |
|------------|-----------|
| `+`        | 3.3V      |
| `GND`      | GND       |
| `CLK`      | GPIO 18   |
| `DT`       | GPIO 19   |
| `SW`       | GPIO 21   |

Change pins in `include/config.h`.

## Quick start

```bash
# Install PlatformIO (one-time)
pip3 install platformio

# Build & upload
pio run --target upload

# Open serial monitor (Ctrl-C to quit)
pio device monitor
```

## VS Code

Install the **PlatformIO IDE** extension. It will detect `platformio.ini` automatically and add Upload / Monitor buttons to the bottom toolbar.

## Config

Edit `include/config.h` to set:
- WiFi SSID / password
- Encoder GPIO pins

## Planned hardware

| Part        | Status    |
|-------------|-----------|
| KY-040 x N  | in progress |
| Accelerometer (MPU-6050 / ADXL345) | planned |
| SSD1306 OLED | planned  |

Uncomment the relevant `lib_deps` lines in `platformio.ini` when you add those parts.
