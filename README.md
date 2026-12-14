| Supported Targets | ESP32-S3 |
| ----------------- | -------- |

# Programming 3 — Capstone Project (`ESP32-S3-DevKitC-1-N8R2`)

ESP-IDF (**v5.1.6**, legacy I2C driver) capstone project using an **ESP32-S3-DevKitC-1-N8R2** with a shared I2C bus (GPIO 38 SDA / GPIO 37 SCL), a 2N7000 level shifter, an LCD1602, an MPU-6050 IMU, a 4x4 matrix keypad, and an RGB LED.

## Hardware & Pinout

* **Target:** `ESP32-S3-DevKitC-1-N8R2`
* **Shared I2C Bus (legacy driver, ESP-IDF v5.1.6):**
  * **SDA:** GPIO 38
  * **SCL:** GPIO 37
  * **LCD1602 + PCF8574 backpack:** 5 V side of the 2N7000 level shifter
  * **MPU-6050:** 3.3 V side
* **4x4 Matrix Keypad:**
  * **Rows:** GPIO 4, 5, 6, 7 (outputs, driven low while scanning)
  * **Columns:** GPIO 15, 16, 17, 18 (inputs with internal pull-ups)
* **RGB LED:** `RED`, `GREEN`, `BLUE` pins configured as outputs with internal pull-ups (`LED_ON = 1`, `LED_OFF = 0`)

## Demo & Hardware Setup

### Wiring & Breadboard
![Hardware Setup](Readme_material/Photo/IMG_4573.png)

### Project Demo
[![Watch the demo](https://img.youtube.com/vi/VIDEO_ID/hqdefault.jpg)](https://youtu.be/NIS1KOsZAuA)

## How to Build and Flash

Set the target and build/flash with `idf.py` (ESP-IDF v5.1.6):

```bash
idf.py set-target esp32s3
idf.py build
idf.py flash monitor
```
├── CMakeLists.txt
├── main
│   ├── CMakeLists.txt
│   ├── i2c_devices.c
│   ├── i2c_devices.h
│   ├── io_hal.c
│   └── io_hal.h
└── README.md                  This is the file you are currently reading
