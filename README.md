# Smart Stress Monitor — ESP32-S3 AIoT System

An edge AI system that classifies human stress levels in real time using biometric and environmental sensor data, displays results on an OLED, drives indicator LEDs, and streams data to ThingSpeak for remote monitoring.

Built on the **ESP32-S3** microcontroller and simulated in **Wokwi**.

---

## Features

- Real-time stress classification (Low / Medium / High) using a weighted scoring model
- Reads Heart Rate (HR), Heart Rate Variability (HRV), Skin temperature (DHT22), and Galvanic Skin Response (GSR)
- OLED display shows live sensor readings and stress label
- Three LEDs (green / yellow / red) provide instant local feedback
- Uploads all sensor fields to **ThingSpeak** every 20 seconds for remote monitoring

---

## Hardware / Simulation

| Component | Role | Pin |
|---|---|---|
| ESP32-S3 DevKitC-1 | Microcontroller | — |
| DHT22 | Skin temperature | GPIO 4 |
| Potentiometer 1 | Simulates HR sensor | GPIO 5 |
| Potentiometer 2 | Simulates GSR sensor | GPIO 6 |
| SSD1306 OLED (128×64) | Display (I2C) | SDA=8, SCL=9 |
| Green LED + 220Ω | Stress LOW indicator | GPIO 15 |
| Yellow LED + 220Ω | Stress MEDIUM indicator | GPIO 16 |
| Red LED + 220Ω | Stress HIGH indicator | GPIO 17 |

> Run the simulation directly in Wokwi using the included `diagram.json`.

---

## Stress Classification Model

A normalised weighted scoring function runs entirely on the ESP32-S3 (edge inference):

| Sensor | Weight | Normalisation range |
|---|---|---|
| Heart Rate | 35% | 55–120 BPM |
| HRV (inverse) | 30% | 20–100 ms |
| Skin Temperature | 20% | 35–38.5 °C |
| GSR | 15% | 0–4095 (12-bit ADC) |

| Score | Label |
|---|---|
| < 0.35 | LOW |
| 0.35 – 0.65 | MEDIUM |
| > 0.65 | HIGH |

---

## ThingSpeak Channel Fields

| Field | Data |
|---|---|
| Field 1 | Heart Rate (BPM) |
| Field 2 | HRV (ms) |
| Field 3 | Temperature (°C) |
| Field 4 | GSR (raw ADC) |
| Field 5 | Stress Level (0=Low, 1=Medium, 2=High) |

---

## Project Structure

```
SmartStressMonitor/
├── SmartStressMonitor.ino   # Main Arduino sketch
├── diagram.json             # Wokwi circuit diagram
├── secrets.h.example        # Credentials template (copy → secrets.h)
├── .gitignore               # Excludes secrets.h from version control
└── README.md
```

---

## Setup

### 1. Clone the repository

```bash
git clone https://github.com/<your-username>/SmartStressMonitor.git
cd SmartStressMonitor
```

### 2. Configure credentials

```bash
cp secrets.h.example secrets.h
```

Edit `secrets.h` and fill in your values:

```cpp
#define WIFI_SSID      "your-wifi-ssid"
#define WIFI_PASS      "your-wifi-password"
#define TS_CHANNEL_ID  your_channel_id
#define TS_WRITE_KEY   "your_write_api_key"
```

> For Wokwi simulation use `WIFI_SSID = "Wokwi-GUEST"` and `WIFI_PASS = ""`.

### 3. Install Arduino libraries

Install these via Arduino IDE > Library Manager:

- `DHT sensor library` — Adafruit
- `Adafruit GFX Library` — Adafruit
- `Adafruit SSD1306` — Adafruit
- `ThingSpeak` — MathWorks

### 4. Run in Wokwi

Open [wokwi.com](https://wokwi.com), create a new ESP32-S3 project, and paste in the contents of `SmartStressMonitor.ino` and `diagram.json`. Press **Start Simulation**.

Adjust the two potentiometers to simulate different HR and GSR levels and watch the stress label update on the OLED and ThingSpeak dashboard.

---

## Module

**LD7182 — AI for IoT**  
Northumbria University
