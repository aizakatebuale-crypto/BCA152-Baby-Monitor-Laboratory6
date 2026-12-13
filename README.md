# BCA152 - Baby Monitor Lab

An ESP-IDF edge machine learning and IoT baby monitoring application running on the **ESP32-S3 Box Lite**. It uses an **Edge Impulse** audio classification model and **ESP-SkaiNet** to detect baby cries in real time, sending mobile alerts via **ESP RainMaker** and integrating with **Amazon Alexa**.

## Technical Requirements

### Hardware
* **ESP32-S3 Box Lite** (uses the built-in dual microphones; no external sensors required)

### Software & Platforms
* **ESP-IDF** (with SPIRAM / PSRAM enabled for ML audio buffers and FreeRTOS static tasks)
* **Edge Impulse:** Cloned `mandymadongyi / Baby-cry-detector` C++ library (EON™ Compiler + Quantized `int8`)
* **ESP RainMaker (Android / iOS):** Device provisioning, remote monitoring, and push notifications
* **Amazon Alexa (Android / iOS):** Voice service integration and routines

## Key Architecture & Memory Management
* `main/AppAudio.hpp` — Captures dual-mic audio via `ESP_AFE_VC_HANDLE`, stores 16 kHz circular buffers and task stacks in external PSRAM (`SPIRAM`), and runs Edge Impulse inference (`run_classifier`).
* `main/AppRmaker.hpp` — Configures the RainMaker node (`Baby node`), device (`Cry sensor`), toggle parameter (`Baby crying`), and triggers mobile push alerts (`esp_rmaker_raise_alert("crying")`).
* `main/AppMem.hpp` — Periodically logs free/total internal heap and SPIRAM statistics every 5 seconds.
* `main/main.cpp` — Initializes memory diagnostics, Wi-Fi/NVS drivers, RainMaker, and audio inference tasks.

## External Dependencies
To compile and flash this project, clone the [Packt reference repository](https://github.com/PacktPublishing/Developing-IoT-Projects-with-ESP32-2nd-edition/tree/main/ch12/baby_monitor) and export the C++ library from Edge Impulse (`edge-impulse-sdk`, `model-parameters`, `tflite-model`), replacing `edge-impulse-sdk/porting/espressif` with the ESP32-S3 Box Lite port from the book repository.

## Build & Flash
    idf.py set-target esp32s3
    idf.py erase-flash flash monitor