# ESP32 Home Automation — Blynk IoT, ThingSpeak & Embedded Web Dashboard

Complete ESP32 Arduino firmware and GitHub-Pages-ready web dashboard featuring **LDR (`Pin 36`)**, **DHT22 (`Pin 32`)**, **Button R1 & Button R2 (`Pin 16` & `Pin 17`)**, **Dual Relays `R1` & `R2` (`Pin 13` & `Pin 12`)**, **SSD1306 128×64 I2C OLED (`Pin 21`/`Pin 22`, `U8g2lib`)**, **Direct ESP32 IP + Offline Hotspot Access**, **Blynk IoT Cloud (1-second sync & control)**, and **ThingSpeak Telemetry Logging**.

---

## Project Structure

- [index.html](index.html) — Web Dashboard (Direct ESP32 IP connection + Blynk IoT Cloud HTTPS Sync + ThingSpeak status + Collected Data Log + `Button R1` / `Button R2` & Threshold Control)
- [ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino](ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino) — Main non-blocking ESP32 firmware (OLED, Auto + Manual Relays, Port 80 Web Server, Blynk IoT, ThingSpeak, UTS Multi-Wi-Fi + Offline SoftAP)
- [ESP32_SmartEnv_Cloud/dashboard_html.h](ESP32_SmartEnv_Cloud/dashboard_html.h) — Embedded `PROGMEM` copy of `index.html` served directly when opening the ESP32 IP address
- [ESP32_SmartEnv_Cloud/config.h](ESP32_SmartEnv_Cloud/config.h) — Reference pinout, threshold, Blynk, and ThingSpeak definitions
- [circuit_schematic.png](circuit_schematic.png) — High-resolution circuit schematic diagram

---

## 1. Hardware Wiring & Pinout

![Circuit Schematic](circuit_schematic.png)

| Component | Module Pin | ESP32 / Power Connection | Control Rule / Notes |
| :--- | :--- | :--- | :--- |
| **LDR Sensor Module** | `VCC` / `GND` | `3.3V` / `GND` | Analog light level (`0–4095` / `0–100%`) |
| | `AO` (Analog) | **`Pin 36`** (`VP` / `GPIO 36`) | **ADC1** (works simultaneously with Wi-Fi) |
| **DHT22 Sensor** | `VCC` / `GND` | `3.3V` / `GND` | Temperature (`°C`) & Humidity (`%`) |
| | `DATA` | **`Pin 32`** (`GPIO 32`) | Digital 1-Wire data signal |
| **Button 1 (`Button R1`)** | Leg 1 / Leg 2 | **`Pin 16`** / `GND` | **Press → Toggles R1 ON/OFF anytime** (`INPUT_PULLUP`) |
| **Button 2 (`Button R2`)** | Leg 1 / Leg 2 | **`Pin 17`** / `GND` | **Press → Toggles R2 ON/OFF anytime** (`INPUT_PULLUP`) |
| **Dual Relay Module** | `VCC` / `GND` | `5V` / `Common GND` | Active-LOW opto-isolated relay board (`230V AC` load output) |
| | `IN1` (**R1**) | **`Pin 13`** (`GPIO 13`) | **`LDR > 2000` → R1 ON, `<= 2000` → R1 OFF** |
| | `IN2` (**R2**) | **`Pin 12`** (`GPIO 12`) | **`Temp > 25.0 °C` → R2 ON, `<= 25.0 °C` → R2 OFF** |
| **SSD1306 128×64 OLED** | `VCC` / `GND` | `3.3V` / `Common GND` | Flicker-free `U8g2lib` display + live IP at bottom |
| | `SDA` / `SCL` | **`Pin 21`** / **`Pin 22`** | Hardware I2C (`100 kHz`) |

### Coexisting Auto + Manual Control Logic
- **1-Second Sensor Refresh:** Sensors, Serial Monitor, OLED, Web Dashboard, and Blynk update every **1 second (`1000 ms`)** without OLED flicker.
- **Auto + Manual Together:** Sensor rules trigger relay changes on **threshold crossings** (`LDR` crossing `2000`, `Temp` crossing `25.0 °C`), while **Button R1 (`Pin 16`)**, **Button R2 (`Pin 17`)**, the **Web Dashboard buttons**, and **Blynk switches (`V3` / `V4`)** can toggle `R1` or `R2` ON/OFF at any time without locking out automatic sensor operation.

---

## 2. Cloud Credentials & Pin Mapping

### Blynk IoT (`ESP32_SmartEnv_Cloud.ino`)
```cpp
#define BLYNK_TEMPLATE_ID   "TMPL68qnfeq_C"
#define BLYNK_TEMPLATE_NAME "ESP32 Home Automation "
#define BLYNK_AUTH_TOKEN    "GCpqNk8PODnfv9sGSPTZPqlu3Z2djQCD"
```

Configure / verify these **Virtual Pin Datastreams** in your Blynk Console (`TMPL68qnfeq_C`):

| Virtual Pin | Name | Data Type | Min / Max | Direction |
| :--- | :--- | :--- | :--- | :--- |
| **`V0`** | Switch 1 (`Button R1` / `Pin 13`) | `Integer` | `0` – `1` | **Two-way** (ESP32 ↔ Blynk ↔ Web) |
| **`V1`** | Switch 2 (`Button R2` / `Pin 12`) | `Integer` | `0` – `1` | **Two-way** (ESP32 ↔ Blynk ↔ Web) |
| **`V2`** | Temperature (`°C`) | `Double` | `0` – `50` | ESP32 → Blynk & Web (every 1s) |
| **`V3`** | Humidity (`%`) | `Integer` | `0` – `100` | ESP32 → Blynk & Web (every 1s) |
| **`V4`** | Ambient Light (`LDR Raw`) | `Double` | `0` – `4095` | ESP32 → Blynk & Web (every 1s) |

### How to See & Click Your Controls Inside Blynk Console
1. In **Developer Zone → My Templates → `ESP32 Home Automation`**, click **Edit** (top-right green button) → open the **`Web Dashboard`** tab → drag two **Switch** widgets (linked to **`Switch 1 (V0)`** and **`Switch 2 (V1)`**) and **Gauge / Label** widgets (linked to **`Temperature (V2)`**, **`Humidity (V3)`**, and **`Ambient Light (V4)`**) → click **Save And Apply**.
2. To actually **click the switches live**, click the **Devices icon (🔍 magnifying glass)** on the left sidebar of Blynk Console → select **`ESP32 Home Automation`** *(controls are only interactive under **Devices**, not inside the Templates editor)*.

### ThingSpeak Channel (`O3VELJLRQN36OVX2`)
- **Write API Key:** `O3VELJLRQN36OVX2` (pushes every **15 seconds**, the fastest rate allowed on ThingSpeak free tier)
- **Field 1:** Temperature (`°C`)
- **Field 2:** Humidity (`%`)
- **Field 3:** LDR Raw (`0–4095`)
- **Field 4:** Relay 1 State (`0` or `1`)
- **Field 5:** Relay 2 State (`0` or `1`)

---

## 3. Arduino IDE Setup & Online / Offline Access

1. In Arduino IDE **Library Manager**, install:
   - **`Blynk`** (by *Volodymyr Shymanskyy*)
   - **`U8g2`** (by *oliver*)
   - **`DHT sensor library`** (by *Adafruit*)
2. Select your **ESP32 Dev Module** board and upload [ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino](ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino).
3. **Online Access (UTS Campus Wi-Fi & GitHub Pages):**
   - Automatically connects to any of the 10 UTS Wi-Fi networks (`UTS-Staff`, `UTS-AS2`, `UTS-FT`, `UTS-Library`, `UTS-RSA`, `UTS-Admin`, `UTS-AS`, `UTS-BE`, `UTS-CE`, `UTS-CE2`).
   - Displays `IP:<address>` on the bottom line of the OLED and responds at both `http://<ESP32_IP>` and `http://esp32.local`.
   - When hosted on **GitHub Pages**, [index.html](index.html) automatically streams live 1-second readings and toggles `Button R1` / `Button R2` anywhere over HTTPS via **Blynk Cloud**.
4. **Offline Access (Built-in ESP32 Hotspot):**
   - Even without internet, the ESP32 always broadcasts Wi-Fi **`ESP32_Monitor`** (password: **`12345678`**).
   - Connect any phone or laptop to `ESP32_Monitor` and open **`http://192.168.4.1`** to view and control the exact same full dashboard offline.
