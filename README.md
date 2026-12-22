# ESP32 Smart Environment Monitor, Button Override & Web Dashboard

Complete ESP32 Arduino firmware and GitHub-Pages-ready web dashboard featuring **LDR (`D34`)**, **DHT22 (`D32`)**, **Push Buttons (`D27` & `D12`)**, **Dual Relays `R1` & `R2` (`D18` & `D19`)**, **SSD1306 128×64 I2C OLED (`D21`/`D22`, `U8g2lib` DisplayKit UI)**, **Direct ESP32 IP Dashboard Control**, **Firebase Public Cloud Sync**, and **Google Sheets Logging**.

---

## Project Structure

- [index.html](index.html) — Web Dashboard (Direct ESP32 IP connection + Public GitHub Pages Cloud Sync + Collected Data Log + Full Relay & Threshold Control)
- [ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino](ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino) — Main non-blocking ESP32 firmware with Port 80 HTTP REST API
- [ESP32_SmartEnv_Cloud/config.h](ESP32_SmartEnv_Cloud/config.h) — Wi-Fi, pins, thresholds, and cloud credentials
- [google_apps_script/Code.gs](google_apps_script/Code.gs) — Optional Google Apps Script for Google Sheets logging
- [circuit_schematic.png](circuit_schematic.png) — High-resolution circuit schematic diagram

---

## 1. Hardware Wiring & Pinout

![Circuit Schematic](circuit_schematic.png)

| Component | Module Pin | ESP32 / Power Connection | Control Rule / Notes |
| :--- | :--- | :--- | :--- |
| **LDR Sensor Module** | `VCC` / `GND` | `3.3V` / `GND` | Analog light level (`0–100%`) |
| | `AO` (Analog) | **`Pin D34`** (`GPIO 34`) | **ADC1** (works while Wi-Fi is active) |
| **DHT22 Sensor** | `VCC` / `GND` | `3.3V` / `GND` | Temperature (`°C`) & Humidity (`%`) |
| | `DATA` | **`Pin D32`** (`GPIO 32`) | Digital 1-Wire data signal |
| **Button 1** | Leg 1 / Leg 2 | **`Pin D27`** / `GND` | **Press → Toggles R1 ON/OFF** (`INPUT_PULLUP`) |
| **Button 2** | Leg 1 / Leg 2 | **`Pin D12`** / `GND` | **Press → Toggles R2 ON/OFF** *(No external 3.3V pull-up on D12!)* |
| **Dual Relay Module** | `VCC` / `GND` | `5V Adapter` / `Common GND` | Active-LOW opto-isolated relay board |
| | `IN1` (**R1**) | **`Pin D18`** (`GPIO 18`) | **Light Low (< 40%) → R1 OPEN (ON), else CLOSE (OFF)** |
| | `IN2` (**R2**) | **`Pin D19`** (`GPIO 19`) | **Temp > 24.0 °C → R2 OPEN (ON), else CLOSE (OFF)** |
| **SSD1306 128×64 OLED** | `VCC` / `GND` | `3.3V` / `Common GND` | DisplayKit `U8g2lib` UI (`ESPCloud` + IP + R1/R2 switches) |
| | `SDA` / `SCL` | **`Pin D21`** / **`Pin D22`** | I2C Address `0x3C` (auto-detects `0x3C` or `0x3D`) |

### Control Logic Summary
1. **Automatic Sensor Mode (Default):**
   - **Low Light:** If Light `< 40%` → **`R1` (`D18`) OPEN (ON)**; else **CLOSE (OFF)**.
   - **Temperature:** If Temperature `> 24.0 °C` → **`R2` (`D19`) OPEN (ON)**; else **CLOSE (OFF)**.
2. **Physical Button Override:**
   - Pressing **Button 1 (`D27`)** immediately toggles **`R1` ON / OFF** (latches `R1` in Manual mode).
   - Pressing **Button 2 (`D12`)** immediately toggles **`R2` ON / OFF** (latches `R2` in Manual mode).
   - Holding either button for **1.5 seconds** (or clicking **Restore All to AUTO** on the dashboard) returns both relays to Automatic Sensor Mode.

---

## 2. Connecting ESP32 to the Dashboard by IP Address

1. Open [ESP32_SmartEnv_Cloud/config.h](ESP32_SmartEnv_Cloud/config.h) and enter your `WIFI_SSID` and `WIFI_PASSWORD`.
2. In Arduino IDE, install **`DHT sensor library`** (Adafruit) and **`U8g2`** (by *oliver*), then upload [ESP32_SmartEnv_Cloud.ino](ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino) to your ESP32.
3. Once connected to Wi-Fi, your ESP32 displays its IP address directly in the **top-right corner of the OLED (`ESPCloud  192.168.x.x`)** (and on OLED Screen 1 — type `1` in Serial Monitor or click **Flip Screen (0 / 1)** on the dashboard).
4. Open [index.html](index.html), type that IP into **Direct ESP32 IP Connection**, and click **Connect IP**:
   - Live sensor readings and on-board ESP32 history stream directly from `http://<ESP32_IP>/api/status`.
   - Every sample and relay event is automatically collected and stored inside the dashboard (**Collected Data Log** tab, with `.CSV` & `.JSON` export).
   - Clicking **Toggle R1**, **Toggle R2**, **Restore All to AUTO**, or **Apply Thresholds** controls the ESP32 instantaneously via `http://<ESP32_IP>/api/control`.

---

## 3. Hosting on GitHub Pages So Anyone Can See Your Data & Control It

Because a local Wi-Fi IP (`192.168.x.x`) is only reachable inside your own router's Wi-Fi network (and `https://*.github.io` blocks unencrypted `http://` mixed content unless explicitly allowed in browser Site Settings), [index.html](index.html) and [ESP32_SmartEnv_Cloud.ino](ESP32_SmartEnv_Cloud/ESP32_SmartEnv_Cloud.ino) include a built-in **Public HTTPS Cloud Bridge** via **Firebase Realtime Database**:

1. **Create a Free Firebase Realtime Database (2 minutes):**
   - Go to `https://console.firebase.google.com` → **Create project** → **Build → Realtime Database → Create Database** (choose *Start in test mode* for quick testing).
   - Copy your database URL (e.g. `https://your-project-default-rtdb.asia-southeast1.firebasedatabase.app`).
2. **Link Both ESP32 and `index.html`:**
   - Paste that URL into `FIREBASE_DATABASE_URL` in [ESP32_SmartEnv_Cloud/config.h](ESP32_SmartEnv_Cloud/config.h#L38) and upload to your ESP32.
   - Open [index.html](index.html), find `PUBLIC_DEFAULT_CONFIG` near the top of the `<script>` section, and paste the same URL into `firebaseUrl: "https://..."`.
3. **Publish to GitHub Pages:**
   - Push this folder (`index.html`, `circuit_schematic.png`, `README.md`, and `ESP32_SmartEnv_Cloud/`) to a GitHub repository.
   - On GitHub, go to **Settings → Pages → Build and deployment → Branch: `main` (`/root`) → Save**.
   - Share your `https://<your-username>.github.io/<repo-name>/` link! Anyone opening it on any phone or laptop anywhere in the world will see your live ESP32 data, your ESP32's IP, your collected data history chart/table, and can toggle `R1`/`R2` remotely.
   - *(Bonus)* You can also click **⬇ Save data_snapshot.json** in the dashboard's **Collected Data Log** tab and commit `data_snapshot.json` to your GitHub repo so historical run logs always display even when your ESP32 is powered off!
