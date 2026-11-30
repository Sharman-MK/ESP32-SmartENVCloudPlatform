# ESP32 Smart Environment Monitor & Multi-Cloud Controller

Complete Arduino firmware and Google Apps Script for an **ESP32** smart environmental monitoring and dual-relay control project using a **DHT22**, **LDR Sensor Module**, **20x4 I2C LCD**, **Dual-Channel Relay** (5V LED Lamp + 5V DC Fan), **Google Sheets Logging**, and multi-cloud integration (**Blynk IoT**, **ThingSpeak**, **Firebase Realtime Database**, and **Arduino IoT Cloud**).

---

## Project Structure

- [ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino](ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino) — Main non-blocking ESP32 firmware
- [ESP32_SmartEnv_Cloud/config.h](ESP32_SmartEnv_Cloud/config.h) — WiFi credentials, cloud API keys, pinout, and threshold settings
- [google_apps_script/Code.gs](google_apps_script/Code.gs) — Google Apps Script Web App for Google Sheets logging
- [index.html](index.html) — Interactive Cloud Dashboard, 20×4 LCD Hardware Twin, & Google Sheets preview (supports both offline simulation and live Firebase RTDB connection)
- [circuit_schematic.png](circuit_schematic.png) — Printable circuit schematic diagram

---

## 1. Hardware Wiring & Pinout (Matches BOM)

![Circuit Schematic](circuit_schematic.png)

> **Important Power Note:** Power the **Dual-Channel Relay `JD-VCC`/`VCC`**, **5V LED Lamp**, and **5V DC Fan** from your **5V Power Supply Adapter**, and connect the **5V Adapter `GND` to ESP32 `GND`** (common ground). This prevents DC fan motor current spikes from resetting the ESP32.

| BOM Item | Component Pin | ESP32 / Power Connection | Notes |
| :--- | :--- | :--- | :--- |
| **2. DHT22 Module** | `VCC` / `+` | `3.3V` | Works cleanly at 3.3V logic |
| | `DATA` / `OUT` | **`GPIO 4`** | Digital 1-Wire signal |
| | `GND` / `-` | `GND` | Common ground |
| **3. LDR Sensor Module** | `VCC` | `3.3V` | Keeps analog voltage within 0–3.3V |
| | `AO` (Analog Out) | **`GPIO 34`** | **Must use ADC1** (`GPIO 32–39`) when WiFi is active |
| | `DO` (Digital Out) | **`GPIO 35`** *(Optional)* | Optional hardware threshold pin |
| | `GND` | `GND` | Common ground |
| **4. 20x4 I2C LCD** | `VCC` | `5V` (`VIN` / 5V Adapter) | 20x4 backlight requires 5V for crisp contrast |
| | `GND` | `GND` | Common ground |
| | `SDA` | **`GPIO 21`** | ESP32 Hardware I2C SDA |
| | `SCL` | **`GPIO 22`** | ESP32 Hardware I2C SCL |
| **5. Dual-Channel Relay** | `VCC` | `5V` (5V Adapter) | Relay coil supply |
| | `GND` | `GND` | Common ground with ESP32 |
| | `IN1` (Channel 1) | **`GPIO 26`** | Controls **5V Output LED Lamp** |
| | `IN2` (Channel 2) | **`GPIO 27`** | Controls **5V DC Fan Unit** |
| **6. 5V LED Lamp** | `+` (Anode) | Relay Ch1 **`NO`** (`COM` -> `+5V`) | Turns ON when Relay Ch1 closes |
| | `-` (Cathode) | `GND` (5V Adapter) | Return path |
| **7. 5V DC Fan Unit** | `+` (Red) | Relay Ch2 **`NO`** (`COM` -> `+5V`) | Turns ON when Relay Ch2 closes |
| | `-` (Black) | `GND` (5V Adapter) | Add a 1N4007 flyback diode across fan if bare motor |
| **10. Optional LoRa (SX1278)** | `NSS / RST / DIO0` | `GPIO 5 / 14 / 2` | Plus SPI `SCK=18`, `MISO=19`, `MOSI=23` (`3.3V` ONLY!) |

---

## 2. Required Arduino IDE Setup

1. **ESP32 Board Package:**
   - In Arduino IDE, go to **Tools -> Board -> Boards Manager**, search **`esp32`** by *Espressif Systems*, and install it.
   - Select **Board:** `ESP32 Dev Module`.
   - *(Tip: If enabling multiple heavy cloud libraries simultaneously, set **Tools -> Partition Scheme** to `Huge APP (3MB No OTA / 1MB SPIFFS)`).*

2. **Install Libraries (`Sketch -> Include Library -> Manage Libraries...`):**
   - **`DHT sensor library`** by *Adafruit* (click *Install All* when prompted to include **`Adafruit Unified Sensor`**)
   - **`LiquidCrystal I2C`** by *Frank de Brabander*
   - **`Blynk`** by *Volodymyr Shymanskyy* *(required when `ENABLE_BLYNK` is `1`)*
   - *(Optional)* **`ArduinoIoTCloud`** by *Arduino* *(only needed if you set `ENABLE_ARDUINO_CLOUD` to `1`)*
   - *(Optional)* **`LoRa`** by *Sandeep Mistry* *(only needed if you set `ENABLE_LORA_FALLBACK` to `1`)*
   - **Google Sheets**, **ThingSpeak**, and **Firebase** use ESP32's built-in `HTTPClient` and `WiFiClientSecure` — **zero extra libraries needed!**

---

## 3. Cloud & Google Sheets Configuration

Open [config.h](ESP32_SmartEnv_Cloud/config.h) and fill in `WIFI_SSID` and `WIFI_PASSWORD`, plus whichever cloud credentials you want active (any credential left as `"YOUR_..."` is automatically skipped without errors).

### A. Google Sheets Logging Setup
1. Create a new Google Sheet in Google Drive.
2. Go to **Extensions -> Apps Script**.
3. Replace the default code with the contents of [google_apps_script/Code.gs](google_apps_script/Code.gs) and press **Ctrl+S**.
4. In the top toolbar dropdown, select **`testLocalAppend`** and click **Run**:
   - Approve the Google permissions prompt (*Advanced -> Go to project (unsafe) -> Allow*).
   - Check your Google Sheet — you will see a formatted green header row and one sample log row!
5. Click **Deploy -> New deployment**:
   - **Select type:** `Web app`
   - **Execute as:** `Me`
   - **Who has access:** **`Anyone`** *(critical so the ESP32 can send data without browser login)*
6. Copy the **Web app URL** (ending in `/exec`) and paste it into `GOOGLE_SCRIPT_URL` in `config.h`.

### B. Blynk IoT Setup (Live Gauges + Relay Override Switches)
1. Go to `https://blynk.cloud` -> **Developer Zone -> My Templates -> + New Template** (Hardware: `ESP32`, Connection: `WiFi`).
2. Open the **Datastreams** tab and create these **Virtual Pins**:
   - **`V0`** — Name: `Temperature`, Type: `Double`, Min: `0`, Max: `60`, Units: `°C`
   - **`V1`** — Name: `Humidity`, Type: `Double`, Min: `0`, Max: `100`, Units: `%`
   - **`V2`** — Name: `Light Level`, Type: `Integer`, Min: `0`, Max: `100`, Units: `%`
   - **`V3`** — Name: `Auto Mode`, Type: `Integer`, Min: `0`, Max: `1`
   - **`V4`** — Name: `LED Lamp`, Type: `Integer`, Min: `0`, Max: `1`
   - **`V5`** — Name: `DC Fan`, Type: `Integer`, Min: `0`, Max: `1`
   - **`V6`** — Name: `Light Status`, Type: `String`
3. Add Gauges (`V0`, `V1`, `V2`), Label (`V6`), and Switch widgets (`V3`, `V4`, `V5`) to your Web Dashboard and Mobile App.
4. Create a **New Device** from that template and copy `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, and `BLYNK_AUTH_TOKEN` into `config.h`.

### C. ThingSpeak Setup
1. Create a channel at `https://thingspeak.com` and enable **Fields 1 to 6**:
   - **Field 1:** Temperature (°C)
   - **Field 2:** Humidity (%)
   - **Field 3:** Light (%)
   - **Field 4:** LED Lamp State (0/1)
   - **Field 5:** DC Fan State (0/1)
   - **Field 6:** Auto Mode (0/1)
2. Copy the **Write API Key** from the *API Keys* tab into `THINGSPEAK_WRITE_API_KEY` in `config.h`.

### D. Firebase Realtime Database Setup
1. In Firebase Console (`https://console.firebase.google.com`), create a **Realtime Database**.
2. Copy your database URL (e.g., `https://your-project-default-rtdb.asia-southeast1.firebasedatabase.app`) into `FIREBASE_DATABASE_URL` in `config.h`.
3. If using authenticated rules, paste your Database Secret (*Project Settings -> Service accounts -> Database secrets*) into `FIREBASE_DATABASE_SECRET` (or leave `""` in Test Mode).
4. Live readings appear under `/smart_env/telemetry`, and editing `/smart_env/control` (`{"autoMode": false, "lamp": true, "fan": false}`) remotely controls the relays!

### E. Arduino IoT Cloud Setup
1. Create an ESP32 Third-Party Device in `https://app.arduino.cc` and save the **Device ID** and **Secret Key** into `ARDUINO_DEVICE_LOGIN_NAME` and `ARDUINO_DEVICE_SECRET_KEY` in `config.h`.
2. Create a Thing with 6 variables matching exact names:
   - `cloudTemperature` (`float`, Read Only)
   - `cloudHumidity` (`float`, Read Only)
   - `cloudLightPercent` (`int`, Read Only)
   - `cloudAutoMode` (`bool`, Read & Write)
   - `cloudLampSwitch` (`bool`, Read & Write)
   - `cloudFanSwitch` (`bool`, Read & Write)
3. Set `#define ENABLE_ARDUINO_CLOUD 1` in `config.h`.

---

## 4. 20x4 LCD Display & Serial Monitor Testing

### Live 20x4 LCD Layout
```text
+--------------------+
|T:28.5°C  H:65.2%   |  <- Row 0: DHT22 Temp & Humidity
|Light: 32% (DARK)   |  <- Row 1: LDR Light % & Condition
|Lamp:ON   Fan:OFF   |  <- Row 2: Relay Ch1 (Lamp) & Ch2 (Fan)
|Mode:AUTO Cloud:OK  |  <- Row 3: Control Mode & Live Sync Status
+--------------------+
```

### Interactive Serial Monitor Commands (`115200` baud)
Test relays and Google Sheets logging immediately during lab demos:
- `A` — Switch to **Automatic Sensor Mode**
- `M` — Switch to **Manual Override Mode**
- `L1` / `L0` — Turn **LED Lamp ON / OFF** (auto-engages Manual Override)
- `F1` / `F0` — Turn **DC Fan ON / OFF** (auto-engages Manual Override)
- `G` — Force an **immediate Google Sheets log** without waiting for the timer
- `S` — Print full sensor, relay, and WiFi status summary
