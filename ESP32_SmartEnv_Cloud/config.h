#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// 1. FEATURE TOGGLES (1 = Enabled, 0 = Disabled)
// ============================================================================
#define ENABLE_HTTP_DASHBOARD   1   // Built-in ESP32 IP REST API (Port 80) for index.html dashboard
#define ENABLE_GOOGLE_SHEETS    1   // Google Apps Script Web App logging
#define ENABLE_FIREBASE         1   // Public Cloud Bridge so GitHub Pages visitors anywhere see live data
#define ENABLE_BLYNK            0   // Set to 1 if also using Blynk (requires Blynk library)
#define ENABLE_THINGSPEAK       1   // Built-in HTTPClient (auto-skips if placeholder key)
#define ENABLE_ARDUINO_CLOUD    0   // Set to 1 if using Arduino IoT Cloud
#define ENABLE_LORA_FALLBACK    0   // Optional offline LoRa module

// ============================================================================
// 2. WIFI CREDENTIALS
// ============================================================================
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"

// ============================================================================
// 3. BLYNK IOT CONFIGURATION (Used only if ENABLE_BLYNK == 1)
// ============================================================================
#define BLYNK_TEMPLATE_ID       "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME     "ESP32 Smart Environment"
#define BLYNK_AUTH_TOKEN        "YOUR_BLYNK_AUTH_TOKEN"

// ============================================================================
// 4. GOOGLE SHEETS (GOOGLE APPS SCRIPT WEB APP URL)
// ============================================================================
#define GOOGLE_SCRIPT_URL       "YOUR_GOOGLE_SCRIPT_WEB_APP_URL"

// ============================================================================
// 5. FIREBASE REALTIME DATABASE (PUBLIC GITHUB PAGES CLOUD SYNC)
// ============================================================================
// Paste your Firebase Realtime Database URL so visitors opening your hosted
// GitHub Pages site from anywhere on the internet can view & control your ESP32!
// Example: "https://your-project-default-rtdb.asia-southeast1.firebasedatabase.app"
#define FIREBASE_DATABASE_URL    "YOUR_FIREBASE_DATABASE_URL"
#define FIREBASE_DATABASE_SECRET ""

// ============================================================================
// 6. THINGSPEAK & ARDUINO CLOUD (OPTIONAL)
// ============================================================================
#define THINGSPEAK_WRITE_API_KEY  "YOUR_THINGSPEAK_WRITE_API_KEY"
#define ARDUINO_DEVICE_LOGIN_NAME "YOUR_ARDUINO_DEVICE_ID"
#define ARDUINO_DEVICE_SECRET_KEY "YOUR_ARDUINO_SECRET_KEY"

// ============================================================================
// 7. EXACT HARDWARE PINOUT (ESP32 DevKit V1)
// ============================================================================
// Sensors
#define PIN_LDR_AO              34    // D34: LDR Analog Output (ADC1_CH6 - WiFi safe)
#define PIN_DHT22               32    // D32: DHT22 Temperature & Humidity Data pin

// Tactile Push Buttons (Wired between GPIO pin and GND; uses internal pull-up)
// NOTE on D12 (GPIO 12): GPIO 12 is an ESP32 boot strapping pin (must not be pulled
// HIGH at reset). Wiring Button 2 between D12 and GND with internal INPUT_PULLUP
// (activated after boot) is 100% boot-safe—do NOT add an external pull-up to 3.3V on D12!
#define PIN_BUTTON_1            27    // D27: Button 1 -> Toggles Relay 1 (R1) ON/OFF
#define PIN_BUTTON_2            12    // D12: Button 2 -> Toggles Relay 2 (R2) ON/OFF
#define BUTTON_ACTIVE_LOW       true  // true = Button wired to GND (INPUT_PULLUP)
#define BUTTON_DEBOUNCE_MS      50UL  // 50 ms debounce filter
#define BUTTON_LONGPRESS_MS     1500UL // Hold either button 1.5s to return to AUTO mode

// Dual-Channel Relay Module
#define PIN_RELAY_1             18    // D18: Relay 1 (R1 - Light / LED Lamp)
#define PIN_RELAY_2             19    // D19: Relay 2 (R2 - Temperature / DC Fan)
#define RELAY_ACTIVE_LOW        true  // Most 5V opto-isolated relay boards are Active-LOW

// SSD1306 128x64 I2C OLED Display (U8g2lib - DisplayKit UI)
#define PIN_I2C_SDA             21    // D21: Hardware I2C SDA
#define PIN_I2C_SCL             22    // D22: Hardware I2C SCL
#define OLED_I2C_ADDR           0x3C  // Standard SSD1306 7-bit I2C address (0x3C or 0x3D)
#define OLED_WIDTH              128
#define OLED_HEIGHT             64

// Optional LoRa SPI Pins (Only used if ENABLE_LORA_FALLBACK == 1)
#define PIN_LORA_SS             5
#define PIN_LORA_RST            14
#define PIN_LORA_DIO0           2
#define LORA_FREQUENCY_HZ       433E6

// ============================================================================
// 8. AUTOMATIC CONTROL THRESHOLDS
// ============================================================================
// Most LM393 LDR modules output ~4095 in darkness and ~0 in bright light.
#define LDR_INVERTED            true

// Rule 1: If light level is low (< 40%), R1 OPEN (ON), else CLOSE (OFF)
#define DEFAULT_LIGHT_LOW_PCT   40    // Below 40% = Low light -> R1 ON
#define LIGHT_HYSTERESIS_PCT    2     // Small 2% deadband prevents relay chatter

// Rule 2: If temperature > 24.0°C, R2 OPEN (ON), else CLOSE (OFF)
#define DEFAULT_TEMP_HIGH_C     24.0f // Above 24.0°C -> R2 ON
#define TEMP_HYSTERESIS_C       0.2f  // Small 0.2°C deadband prevents relay chatter

// ============================================================================
// 9. TIMING INTERVALS (Milliseconds - Non-blocking)
// ============================================================================
#define INTERVAL_SENSOR_MS      2000UL   // Read DHT22 (D32) & LDR (D34) every 2 seconds
#define INTERVAL_OLED_MS        1000UL   // Redraw SSD1306 OLED every 1s (or immediately when g_dirty)
#define INTERVAL_HISTORY_MS     5000UL   // Record sample in on-board dashboard ring buffer
#define INTERVAL_WIFI_RETRY_MS  10000UL  // Retry WiFi connection every 10 seconds
#define INTERVAL_BLYNK_PUSH_MS  3000UL   // Push telemetry to Blynk every 3 seconds
#define INTERVAL_FIREBASE_MS    3000UL   // Sync Firebase Cloud Dashboard every 3 seconds
#define INTERVAL_THINGSPEAK_MS  20000UL  // ThingSpeak free tier (>= 15 seconds)
#define INTERVAL_SHEETS_LOG_MS  30000UL  // Append row to Google Sheets every 30 seconds

#endif // CONFIG_H
