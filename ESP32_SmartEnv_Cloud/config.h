#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// 1. FEATURE TOGGLES (1 = Enabled, 0 = Disabled)
// ============================================================================
// Google Sheets, ThingSpeak, and Firebase use ESP32's built-in HTTPClient
// (no extra cloud libraries required) and automatically skip network calls
// until you replace their "YOUR_..." placeholder credentials below.
#define ENABLE_GOOGLE_SHEETS    1
#define ENABLE_BLYNK            1   // Requires "Blynk" library in Arduino IDE
#define ENABLE_THINGSPEAK       1   // Uses built-in HTTPClient
#define ENABLE_FIREBASE         1   // Uses built-in HTTPClient + WiFiClientSecure
#define ENABLE_ARDUINO_CLOUD    0   // Set to 1 if using Arduino IoT Cloud (requires ArduinoIoTCloud lib)
#define ENABLE_LORA_FALLBACK    0   // Optional Item 10: Set to 1 if SX1278 LoRa module is wired

// ============================================================================
// 2. WIFI CREDENTIALS
// ============================================================================
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"

// ============================================================================
// 3. BLYNK IOT CONFIGURATION (Must appear before <BlynkSimpleEsp32.h>)
// ============================================================================
// Virtual Pin Map in Blynk Console / Mobile App:
//   V0 : Temperature (°C)   - Double, 0 to 60
//   V1 : Humidity (%)       - Double, 0 to 100
//   V2 : Light Level (%)    - Integer, 0 to 100
//   V3 : Auto Mode Switch   - Integer, 0 (Manual) or 1 (Auto)
//   V4 : LED Lamp Switch    - Integer, 0 (OFF) or 1 (ON)
//   V5 : DC Fan Switch      - Integer, 0 (OFF) or 1 (ON)
//   V6 : Light Condition    - String ("DARK", "NORMAL", "BRIGHT")
#define BLYNK_TEMPLATE_ID       "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME     "ESP32 Smart Environment"
#define BLYNK_AUTH_TOKEN        "YOUR_BLYNK_AUTH_TOKEN"

// ============================================================================
// 4. GOOGLE SHEETS (GOOGLE APPS SCRIPT WEB APP URL)
// ============================================================================
// Paste your deployed Web App URL ending in /exec from Google Apps Script:
// Example: "https://script.google.com/macros/s/AKfycbx.../exec"
#define GOOGLE_SCRIPT_URL       "YOUR_GOOGLE_SCRIPT_WEB_APP_URL"

// ============================================================================
// 5. THINGSPEAK CONFIGURATION
// ============================================================================
// Channel Fields:
//   Field 1: Temperature (°C) | Field 2: Humidity (%) | Field 3: Light (%)
//   Field 4: Lamp State (0/1) | Field 5: Fan State (0/1) | Field 6: Auto Mode (0/1)
#define THINGSPEAK_WRITE_API_KEY "YOUR_THINGSPEAK_WRITE_API_KEY"

// ============================================================================
// 6. FIREBASE REALTIME DATABASE CONFIGURATION
// ============================================================================
// Example URL (no trailing slash):
//   "https://your-project-default-rtdb.asia-southeast1.firebasedatabase.app"
// Leave FIREBASE_DATABASE_SECRET empty "" if test rules are open, or paste
// your Database Secret / Legacy Token for authenticated REST access.
#define FIREBASE_DATABASE_URL    "YOUR_FIREBASE_DATABASE_URL"
#define FIREBASE_DATABASE_SECRET ""

// ============================================================================
// 7. ARDUINO IOT CLOUD CONFIGURATION (Used when ENABLE_ARDUINO_CLOUD == 1)
// ============================================================================
#define ARDUINO_DEVICE_LOGIN_NAME "YOUR_ARDUINO_DEVICE_ID"
#define ARDUINO_DEVICE_SECRET_KEY "YOUR_ARDUINO_SECRET_KEY"

// ============================================================================
// 8. HARDWARE PINOUT (ESP32 DevKit V1)
// ============================================================================
// NOTE: GPIO 34 is on ADC1, which works reliably while ESP32 WiFi is active.
//       Never connect analog sensors to ADC2 pins (GPIO 0,2,4,12-15,25-27) with WiFi!
#define PIN_DHT22               4     // DHT22 Data pin
#define PIN_LDR_AO              34    // LDR Module Analog Output (AO) -> ADC1_CH6
#define PIN_LDR_DO              35    // LDR Module Digital Output (DO) -> Optional

// 20x4 I2C LCD Module (Standard ESP32 Hardware I2C)
#define PIN_I2C_SDA             21
#define PIN_I2C_SCL             22
#define LCD_I2C_ADDR            0x27  // Change to 0x3F if your LCD uses PCF8574A
#define LCD_COLS                20
#define LCD_ROWS                4

// Dual-Channel Relay Module
#define PIN_RELAY_LAMP          26    // Relay Channel 1 -> 5V Output LED Lamp
#define PIN_RELAY_FAN           27    // Relay Channel 2 -> 5V DC Fan Unit
#define RELAY_ACTIVE_LOW        true  // Most 5V opto-isolated relay boards are Active-LOW

// Optional Item 10: SX1278 / RA-02 LoRa SPI Pins (Only used if ENABLE_LORA_FALLBACK == 1)
#define PIN_LORA_SS             5
#define PIN_LORA_RST            14
#define PIN_LORA_DIO0           2
#define LORA_FREQUENCY_HZ       433E6 // 433 MHz (common in Malaysia/Asia) or 915E6

// ============================================================================
// 9. SENSOR CALIBRATION & AUTOMATIC CONTROL THRESHOLDS (WITH HYSTERESIS)
// ============================================================================
// Most LM393 LDR modules output ~4095 in darkness and ~0 in bright light.
// Set LDR_INVERTED to false if your voltage divider outputs higher values in bright light.
#define LDR_INVERTED            true

// LED Lamp Auto Thresholds (Light %)
// Hysteresis prevents rapid relay clicking near the threshold boundary:
//   Lamp turns ON  when Light <= 35% (Dark)
//   Lamp turns OFF when Light >= 45% (Bright enough)
#define LIGHT_LAMP_ON_PERCENT   35
#define LIGHT_LAMP_OFF_PERCENT  45

// DC Fan Auto Thresholds (DHT22 Temperature °C & Humidity %)
//   Fan turns ON  when Temp >= 30.0°C  OR Humidity >= 80.0%
//   Fan turns OFF when Temp <= 28.5°C AND Humidity <= 75.0%
#define TEMP_FAN_ON_C           30.0f
#define TEMP_FAN_OFF_C          28.5f
#define HUM_FAN_ON_PERCENT      80.0f
#define HUM_FAN_OFF_PERCENT     75.0f

// ============================================================================
// 10. TIMING INTERVALS (Milliseconds - Non-blocking)
// ============================================================================
#define INTERVAL_SENSOR_MS      2500UL   // Read DHT22 & LDR every 2.5 seconds
#define INTERVAL_LCD_MS         1000UL   // Refresh 20x4 LCD every 1.0 second
#define INTERVAL_WIFI_RETRY_MS  10000UL  // Retry WiFi connection every 10 seconds
#define INTERVAL_BLYNK_PUSH_MS  3000UL   // Push telemetry to Blynk every 3 seconds
#define INTERVAL_FIREBASE_MS    5000UL   // Sync Firebase RTDB every 5 seconds
#define INTERVAL_THINGSPEAK_MS  20000UL  // ThingSpeak free tier requires >= 15 seconds
#define INTERVAL_SHEETS_LOG_MS  30000UL  // Log row to Google Sheets every 30 seconds

#endif // CONFIG_H
