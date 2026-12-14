# BCA152 - Baby Monitor Lab

An ESP-IDF edge machine learning and IoT baby monitoring application adapted for the **ESP32-WROOM / ESP32 DevKit** paired with an external **INMP441 I2S MEMS Microphone**. It captures 16 kHz audio via native ESP-IDF I2S drivers, runs a quantized **Edge Impulse** audio classification model (`int8`) locally, and sends mobile push alerts via **ESP RainMaker** and **Amazon Alexa**.

## Technical Requirements

### Hardware Components
| Component | Quantity | Description / Role |
| :--- | :---: | :--- |
| **ESP32 DevKit (ESP32-WROOM-32)** | 1 | Main dual-core microcontroller running ESP-IDF and FreeRTOS |
| **INMP441 Omnidirectional I2S Microphone** | 1 | Digital 24-bit I2S MEMS microphone for 16 kHz audio capture |
| **Breadboard & Jumper Wires** | 1 set | For prototyping and connecting the INMP441 to the ESP32 |
| **Micro-USB / USB-C Data Cable** | 1 | Power supply, firmware flashing, and serial monitoring |

### Hardware Wiring & Pin Allocation
Connect the **INMP441** module to the **ESP32 DevKit** using the following pin mapping:

| INMP441 Pin | ESP32 Pin | Electrical & Signal Notes |
| :--- | :---: | :--- |
| **VDD** | `3V3` | 3.3 V regulated power supply (do not connect to 5 V) |
| **GND** | `GND` | Common ground |
| **L/R** | `GND` | Tied to `GND` to select the **Left** I2S audio channel |
| **WS** (Word Select / LRCLK) | `GPIO25` | I2S Frame Clock (16 kHz sample rate) |
| **SCK** (Serial Clock / BCLK) | `GPIO26` | I2S Bit Clock |
| **SD** (Serial Data / DOUT) | `GPIO33` | I2S Digital Audio Data input to ESP32 |

### Software & Platforms
* **ESP-IDF (C/C++)** with FreeRTOS and native `driver/i2s_std.h`
* **Edge Impulse:** Cloned `mandymadongyi / Baby-cry-detector` C++ library (EON™ Compiler + Quantized `int8`)
* **ESP RainMaker (Android / iOS):** Device provisioning, remote monitoring, and push notifications
* **Amazon Alexa (Android / iOS):** Voice service integration and smart home routines

## Key Architecture & Memory Optimization (Classic ESP32)
Because the classic ESP32-WROOM lacks external PSRAM, this adaptation removes the heavy ESP-SkaiNet 2-mic AFE and reads single-channel 16 kHz audio directly via the native ESP-IDF I2S driver into internal SRAM:
* `main/AppAudio.hpp` — Initializes I2S standard RX mode (`GPIO25`, `GPIO26`, `GPIO33`), down-scales 32-bit I2S frames to 16-bit PCM samples (`16000` samples), and runs Edge Impulse inference (`run_classifier`).
* `main/AppRmaker.hpp` — Configures the RainMaker node (`Baby node`), device (`Cry sensor`), toggle parameter (`Baby crying`), and triggers mobile push alerts (`esp_rmaker_raise_alert("crying")`).
* `main/AppMem.hpp` — Periodically logs free/minimum internal DRAM heap statistics every 5 seconds.
* `main/main.cpp` — Initializes memory diagnostics, Wi-Fi/NVS drivers, RainMaker, and the audio inference task.

## Build & Flash
    idf.py set-target esp32
    idf.py erase-flash flash monitor
