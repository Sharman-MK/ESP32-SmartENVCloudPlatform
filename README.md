# ESP32 Smart Environment Monitor, OLED, Web Dashboard & Telegram Bot

Complete ESP32 project with **LDR (`Pin 36`)**, **DHT22 (`Pin 32`)**, **Push Buttons (`Pin 16` & `Pin 17`)**, **Dual Relays (`Pin 13` & `Pin 12`)**, **SSD1306 128×64 I2C OLED (`SDA=21`, `SCL=22`)**, **Embedded Web Dashboard (`index.html` hosted on the ESP32)**, **WiFiManager (works on any Wi-Fi)**, and a **Telegram Bot** with live graphs and CSV/Sheets downloads.

---

## Project Structure

- [ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino](ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino) — Main ESP32 sketch (sensors, interrupt buttons, OLED, `WiFiManager`, LittleFS logger, HTTP server, and Telegram Bot)
- [ESP32_SmartEnv_Cloud/web_ui.h](ESP32_SmartEnv_Cloud/web_ui.h) — `PROGMEM`-embedded copy of `index.html` served directly by the ESP32 at `http://<ESP32_IP>/`
- [index.html](index.html) — Live web dashboard (real-time telemetry, statistical analysis, OLED mirror, `Button R1` / `Button R2` controls, and CSV download)

---

## 1. Hardware Wiring & Pinout

| Component | Module Pin | ESP32 Pin | Notes / Control Rule |
| :--- | :--- | :--- | :--- |
| **LDR Sensor Module** | `VCC` / `GND` | `3.3V` / `GND` | Analog light reading (`0–4095`) |
| | `AO` | **`Pin 36`** (`VP`) | **LDR > 2000 → Relay 1 ON**, **≤ 2000 → Relay 1 OFF** |
| **DHT22 Sensor** | `VCC` / `GND` | `3.3V` / `GND` | Temperature (`°C`) & Humidity (`%`) |
| | `DATA` / `OUT` | **`Pin 32`** | **Temp > 25.0 °C → Relay 2 ON**, **≤ 25.0 °C → Relay 2 OFF** *(Note: `GPIO 34` is input-only on ESP32, so `Pin 32` is used)* |
| **Button 1** | Diagonal legs | **`Pin 16`** / `GND` | Hardware interrupt (`INPUT_PULLUP`) — toggles **Relay 1 ON/OFF** anytime |
| **Button 2** | Diagonal legs | **`Pin 17`** / `GND` | Hardware interrupt (`INPUT_PULLUP`) — toggles **Relay 2 ON/OFF** anytime |
| **Dual Relay Module** | `VCC` / `GND` | `5V` / `GND` | Active-LOW (`LOW` = ON, `HIGH` = OFF) |
| | `IN1` (**R1**) | **`Pin 13`** | Controlled by LDR, Button 1, Dashboard `Button R1`, and Telegram `/Relay 1` |
| | `IN2` (**R2**) | **`Pin 12`** | Controlled by DHT22 Temp, Button 2, Dashboard `Button R2`, and Telegram `/Relay 2` |
| **SSD1306 128×64 OLED** | `VCC` / `GND` | `3.3V` / `GND` | `U8g2lib` (`0x3C`) |
| | `SDA` / `SCL` | **`Pin 21`** / **`Pin 22`** | Displays ESP32 IP, Temp, Humidity, LDR, and `R1`/`R2` status |

### Hybrid Auto + Manual Control
- **Auto + Manual Together:** Sensor rules (`LDR > 2000`, `Temp > 25.0 °C`) trigger on **threshold crossings**, so pressing **Button 1 (`16`)**, **Button 2 (`17`)**, Dashboard **Button R1/R2**, or Telegram **`/Relay 1` / `/Relay 2`** toggles a relay immediately without locking out future automatic sensor changes.

---

## 2. Arduino IDE Setup & Upload

1. **Install Required Libraries** (`Sketch → Include Library → Manage Libraries...`):
   - **`WiFiManager`** by *tzapu*
   - **`U8g2`** by *oliver*
   - **`DHT sensor library`** by *Adafruit* (install `Adafruit Unified Sensor` when prompted)
2. **Board Settings:**
   - **Board:** `ESP32 Dev Module`
   - **Partition Scheme:** **`Huge APP (3MB No OTA / 1MB SPIFFS)`** *(recommended for `WiFiManager` + `LittleFS` + `WebServer` + HTTPS)*
3. Open [ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino](ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino) and click **Upload**.

---

## 3. Connecting to Any Wi-Fi (`WiFiManager`)

1. On first boot (or when moving to a new Wi-Fi network), the ESP32 creates a Wi-Fi hotspot named **`ESP32-Monitor`** (shown on the OLED).
2. Connect to **`ESP32-Monitor`** from your phone or laptop, select your Wi-Fi network, and enter the password.
3. Once connected, the ESP32 displays its **IP address** in the top-right corner of the OLED and syncs NTP time (`UTC+8`) for data logging.

---

## 4. Telegram Bot Commands

Anyone with access to your Telegram bot can view live data, control relays, and download logs from anywhere:

- **`/live`** — Sends a real-time QuickChart line graph (`Temp` & `LDR`) with live sensor/relay values and updates the message automatically every 5 seconds for 60 seconds (with **Extend Live** / **Stop** buttons).
- **`/view`** — Replies with the direct `http://<ESP32_IP>/` link to open the embedded `index.html` dashboard.
- **`/Relay 1`** *(also `/relay1`, `/r1`)* — Toggles **Relay 1 (`Pin 13`)** ON/OFF.
- **`/Relay 2`** *(also `/relay2`, `/r2`)* — Toggles **Relay 2 (`Pin 12`)** ON/OFF.
- **`/download`** — Prompts you to choose **Past 1 Hour**, **Past 1 Day**, **Past 1 Week**, or **Past 1 Month**, then sends the filtered `.csv` file (Google Sheets / Excel format) from ESP32 **LittleFS** (`/logs.csv`).

---

## 5. Embedded Web Dashboard (`index.html`)

- Open `http://<ESP32_IP>/` in your browser (or open [index.html](index.html) locally and enter the ESP32 IP).
- Displays live **Temperature**, **Humidity**, **LDR**, **OLED Mirror**, **Live Statistical Analysis** (Temp Min/Max, Temp Avg, LDR Avg, R1/R2 ON Duty %), **Button R1** / **Button R2** controls, real-time trend chart, and **1 Hour / 1 Day / 1 Week / 1 Month** Sheets CSV downloads.

---

## 6. Troubleshooting Serial Monitor (`115200` baud)

The ESP32 prints live status every second:
`LDR:2450 | T:26.2C | Btn1(16):1 | Btn2(17):1 | R1:ON | R2:ON`
- **Buttons:** Idle must read `1`, and pressing must drop to `0`. If stuck at `0`, rotate the 4-pin tactile button 90° (use diagonal legs). If stuck at `1`, verify the other leg goes to `GND` (not `3.3V`). *(If using an ESP32-WROVER with PSRAM on `16/17`, move buttons to `25/26` or `27/14`.)*
- **DHT22:** Verify the data pin is wired to **`Pin 32`** (not `34`).
