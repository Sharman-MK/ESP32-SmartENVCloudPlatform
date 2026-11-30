/*
 * ============================================================================
 * ESP32 Smart Environment Monitoring & Dual-Relay Control System
 * ============================================================================
 * Hardware (BOM):
 *   1. ESP32 Microcontroller Board
 *   2. DHT22 Temperature & Humidity Sensor Module (GPIO 4)
 *   3. LDR Light Sensor Module (Analog AO -> GPIO 34 [ADC1], DO -> GPIO 35)
 *   4. 20x4 Character I2C LCD Screen Module (SDA -> GPIO 21, SCL -> GPIO 22)
 *   5. Dual-Channel Relay Module (Ch1 Lamp -> GPIO 26, Ch2 Fan -> GPIO 27)
 *   6. 5V Output LED Lamp (Simulated Load on Relay Ch1)
 *   7. 5V DC Fan Unit (Simulated Load on Relay Ch2)
 *   8. Optional SX1278 LoRa Offline Radio Fallback (SPI, configurable)
 *
 * Cloud & Data Logging Integrations (Configurable in config.h):
 *   - Google Sheets Logging (via Google Apps Script HTTPS Web App)
 *   - Blynk IoT (Live Gauges + Auto/Manual Relay Override Switches)
 *   - ThingSpeak (Live 6-Field Telemetry Channels)
 *   - Firebase Realtime Database (Bidirectional JSON Telemetry & Relay Control)
 *   - Arduino IoT Cloud (Cloud Variables + Read/Write Dashboard Switches)
 *
 * Serial Monitor Commands (115200 baud) for Quick Lab Testing:
 *   A   -> Enable AUTO sensor mode
 *   M   -> Enable MANUAL override mode
 *   L1  -> Turn LED Lamp ON  (switches to Manual mode)
 *   L0  -> Turn LED Lamp OFF (switches to Manual mode)
 *   F1  -> Turn DC Fan ON    (switches to Manual mode)
 *   F0  -> Turn DC Fan OFF   (switches to Manual mode)
 *   G   -> Force an immediate Google Sheets log entry
 *   S   -> Print full sensor, relay, and cloud status summary
 * ============================================================================
 */

#include "config.h"

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

#if ENABLE_BLYNK
  #include <BlynkSimpleEsp32.h>
#endif

#if ENABLE_ARDUINO_CLOUD
  #include <ArduinoIoTCloud.h>
  #include <Arduino_ConnectionHandler.h>
#endif

#if ENABLE_LORA_FALLBACK
  #include <SPI.h>
  #include <LoRa.h>
#endif

// ============================================================================
// HARDWARE INSTANCES
// ============================================================================
DHT dht(PIN_DHT22, DHT22);
LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

// Custom LCD character slot 1 (0x01) for Degree symbol (°)
// Slot 1 (non-zero) allows embedding '\x01' directly inside C strings.
static uint8_t DEGREE_CHAR_BITMAP[8] = {
  0b00110,
  0b01001,
  0b01001,
  0b00110,
  0b00000,
  0b00000,
  0b00000,
  0b00000
};

// ============================================================================
// SYSTEM STATE VARIABLES
// ============================================================================
static float temperatureC    = 0.0f;
static float humidityPct     = 0.0f;
static bool  dhtValid        = false;
static uint8_t dhtFailCount  = 0;

static int   ldrRawValue     = 0;
static int   lightPercent    = 0;

static bool  autoMode        = true;   // true = Sensor Auto, false = Manual Override
static bool  lampState       = false;  // true = LED Lamp Relay ON
static bool  fanState        = false;  // true = DC Fan Relay ON

// LCD line cache to eliminate flicker and unnecessary I2C writes
static char  lcdCache[LCD_ROWS][LCD_COLS + 1];
static char  statusBanner[12]     = "Booting...";
static unsigned long bannerUntilMs = 0;

// Non-blocking task timers
static unsigned long lastSensorMs     = 0;
static unsigned long lastLcdMs        = 0;
static unsigned long lastWifiRetryMs  = 0;
static unsigned long lastBlynkPushMs  = 0;
static unsigned long lastBlynkConnMs  = 0;
static unsigned long lastFirebaseMs   = 0;
static unsigned long lastThingSpeakMs = 0;
static unsigned long lastSheetsLogMs  = 0;

// Cloud configuration flags (evaluated once in setup)
static bool cfgWifiValid       = false;
static bool cfgSheetsValid     = false;
static bool cfgBlynkValid      = false;
static bool cfgThingSpeakValid = false;
static bool cfgFirebaseValid   = false;
static bool cfgArduinoValid    = false;

static bool firebaseInitialized  = false;
static bool firebaseControlDirty = true;
static bool loraReady            = false;

// ============================================================================
// FORWARD DECLARATIONS
// ============================================================================
bool hasRealCredential(const char* value);
void setStatusBanner(const char* text, unsigned long holdMs);
void applyRelayOutputs();
void setAutoMode(bool enableAuto, const char* source);
void setManualRelay(bool isLamp, bool turnOn, const char* source);
void evaluateAutoControl();
const char* getLightCondition();
void readSensors();
void updateLcdDisplay();
void maintainWifi();
void logToGoogleSheets();
void pushToThingSpeak();
void syncFirebase();
void handleSerialCommands();
void printSystemSummary();

#if ENABLE_BLYNK
void syncBlynkControls();
void pushBlynkTelemetry();
#endif

#if ENABLE_ARDUINO_CLOUD
void onCloudAutoModeChange();
void onCloudLampSwitchChange();
void onCloudFanSwitchChange();

float cloudTemperature = 0.0f;
float cloudHumidity    = 0.0f;
int   cloudLightPercent = 0;
bool  cloudAutoMode    = true;
bool  cloudLampSwitch  = false;
bool  cloudFanSwitch   = false;

WiFiConnectionHandler ArduinoIoTPreferredConnection(WIFI_SSID, WIFI_PASSWORD);
#endif

// ============================================================================
// UTILITY & HARDWARE HELPERS
// ============================================================================
bool hasRealCredential(const char* value) {
  if (value == nullptr || value[0] == '\0') return false;
  if (strncmp(value, "YOUR_", 5) == 0) return false;
  return true;
}

void setStatusBanner(const char* text, unsigned long holdMs) {
  strncpy(statusBanner, text, sizeof(statusBanner) - 1);
  statusBanner[sizeof(statusBanner) - 1] = '\0';
  bannerUntilMs = millis() + holdMs;
}

const char* getLightCondition() {
  if (lightPercent <= LIGHT_LAMP_ON_PERCENT) return "DARK";
  if (lightPercent >= 70)                    return "BRIGHT";
  return "NORMAL";
}

void writeRelayPin(uint8_t pin, bool turnOn) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(pin, turnOn ? LOW : HIGH);
  } else {
    digitalWrite(pin, turnOn ? HIGH : LOW);
  }
}

void applyRelayOutputs() {
  writeRelayPin(PIN_RELAY_LAMP, lampState);
  writeRelayPin(PIN_RELAY_FAN, fanState);

#if ENABLE_ARDUINO_CLOUD
  cloudAutoMode   = autoMode;
  cloudLampSwitch = lampState;
  cloudFanSwitch  = fanState;
#endif
}

// ============================================================================
// AUTO & MANUAL OVERRIDE CONTROL ENGINE
// ============================================================================
void evaluateAutoControl() {
  if (!autoMode) return;

  bool prevLamp = lampState;
  bool prevFan  = fanState;

  // 1. Automatic LED Lamp Control via LDR (with hysteresis)
  if (lightPercent <= LIGHT_LAMP_ON_PERCENT) {
    lampState = true;
  } else if (lightPercent >= LIGHT_LAMP_OFF_PERCENT) {
    lampState = false;
  }

  // 2. Automatic DC Fan Control via DHT22 Temp/Humidity (with hysteresis)
  if (dhtValid) {
    if (temperatureC >= TEMP_FAN_ON_C || humidityPct >= HUM_FAN_ON_PERCENT) {
      fanState = true;
    } else if (temperatureC <= TEMP_FAN_OFF_C && humidityPct <= HUM_FAN_OFF_PERCENT) {
      fanState = false;
    }
  }

  applyRelayOutputs();

  if (lampState != prevLamp || fanState != prevFan) {
    Serial.printf("[AUTO] Relay update -> Lamp:%s | Fan:%s (Light:%d%%, Temp:%.1fC, Hum:%.1f%%)\n",
                  lampState ? "ON" : "OFF",
                  fanState  ? "ON" : "OFF",
                  lightPercent, temperatureC, humidityPct);
    firebaseControlDirty = true;
#if ENABLE_BLYNK
    syncBlynkControls();
#endif
  }
}

void setAutoMode(bool enableAuto, const char* source) {
  autoMode = enableAuto;
  Serial.printf("[MODE] %s switched mode to %s\n", source, autoMode ? "AUTO" : "MANUAL");
  setStatusBanner(autoMode ? "Mode->AUTO" : "Mode->MAN", 2500);

  if (autoMode) {
    evaluateAutoControl();
  } else {
    applyRelayOutputs();
  }

  firebaseControlDirty = true;
#if ENABLE_BLYNK
  syncBlynkControls();
#endif
}

void setManualRelay(bool isLamp, bool turnOn, const char* source) {
  // Flipping a relay switch manually automatically engages Manual Override mode
  autoMode = false;
  if (isLamp) {
    lampState = turnOn;
  } else {
    fanState = turnOn;
  }
  applyRelayOutputs();

  Serial.printf("[MANUAL] %s set %s -> %s (Auto Override Active)\n",
                source,
                isLamp ? "LED Lamp" : "DC Fan",
                turnOn ? "ON" : "OFF");
  setStatusBanner(isLamp ? (turnOn ? "Lamp->ON" : "Lamp->OFF")
                         : (turnOn ? "Fan->ON"  : "Fan->OFF"), 2500);

  firebaseControlDirty = true;
#if ENABLE_BLYNK
  syncBlynkControls();
#endif
}

// ============================================================================
// SENSOR ACQUISITION (DHT22 + LDR ADC1)
// ============================================================================
void readSensors() {
  // 1. Multi-sample ESP32 ADC1 read on GPIO 34 for smooth LDR readings
  long adcSum = 0;
  const int SAMPLES = 8;
  for (int i = 0; i < SAMPLES; i++) {
    adcSum += analogRead(PIN_LDR_AO);
  }
  ldrRawValue = (int)(adcSum / SAMPLES);

  int normalizedAdc = LDR_INVERTED ? (4095 - ldrRawValue) : ldrRawValue;
  lightPercent = constrain(map(normalizedAdc, 0, 4095, 0, 100), 0, 100);

  // 2. Read DHT22 Temperature & Humidity
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (!isnan(h) && !isnan(t) && h >= 0.0f && h <= 100.0f && t > -40.0f && t < 85.0f) {
    temperatureC = t;
    humidityPct  = h;
    dhtValid     = true;
    dhtFailCount = 0;
  } else {
    if (dhtFailCount < 10) dhtFailCount++;
    if (dhtFailCount >= 3) {
      dhtValid = false;
    }
    Serial.println("[DHT22] Warning: Failed to read valid sample from DHT22");
  }

#if ENABLE_ARDUINO_CLOUD
  if (dhtValid) {
    cloudTemperature = temperatureC;
    cloudHumidity    = humidityPct;
  }
  cloudLightPercent = lightPercent;
#endif

  // Evaluate automatic thresholds immediately with fresh sensor values
  evaluateAutoControl();
}

// ============================================================================
// 20x4 I2C LCD DISPLAY ENGINE (FLICKER-FREE LINE BUFFERING)
// ============================================================================
void scanI2CBusForLcd() {
  Serial.println("[I2C] Scanning bus (SDA=21, SCL=22)...");
  bool foundConfiguredAddr = false;
  uint8_t fallbackAddr     = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("[I2C] Device detected at 0x%02X\n", addr);
      if (addr == LCD_I2C_ADDR) {
        foundConfiguredAddr = true;
      } else if (addr == 0x27 || addr == 0x3F) {
        fallbackAddr = addr;
      }
    }
  }

  if (!foundConfiguredAddr) {
    if (fallbackAddr != 0) {
      Serial.printf("[LCD] WARNING: No LCD at 0x%02X, but found 0x%02X! Update LCD_I2C_ADDR in config.h.\n",
                    LCD_I2C_ADDR, fallbackAddr);
    } else {
      Serial.printf("[LCD] WARNING: No I2C response at 0x%02X. Check SDA(21)/SCL(22) & 5V/GND wiring.\n",
                    LCD_I2C_ADDR);
    }
  }
}

void writeLcdRow(uint8_t row, const char* content) {
  if (row >= LCD_ROWS) return;

  char padded[LCD_COLS + 1];
  size_t len = strlen(content);
  for (size_t i = 0; i < LCD_COLS; i++) {
    padded[i] = (i < len) ? content[i] : ' ';
  }
  padded[LCD_COLS] = '\0';

  if (strncmp(lcdCache[row], padded, LCD_COLS) != 0) {
    strncpy(lcdCache[row], padded, LCD_COLS + 1);
    lcd.setCursor(0, row);
    lcd.print(padded);
  }
}

void updateLcdDisplay() {
  char line[24];

  // Row 0: Temperature & Humidity -> "T:28.5°C  H:65.2%   "
  if (dhtValid) {
    snprintf(line, sizeof(line), "T:%4.1f\x01" "C  H:%4.1f%%", temperatureC, humidityPct);
  } else {
    snprintf(line, sizeof(line), "T: --.-\x01" "C  H: --.-%%");
  }
  writeLcdRow(0, line);

  // Row 1: Light Percentage & State -> "Light: 42% (NORMAL) "
  snprintf(line, sizeof(line), "Light:%3d%% (%s)", lightPercent, getLightCondition());
  writeLcdRow(1, line);

  // Row 2: Dual Relay States -> "Lamp:ON   Fan:OFF   "
  snprintf(line, sizeof(line), "Lamp:%-3s  Fan:%-3s",
           lampState ? "ON" : "OFF",
           fanState  ? "ON" : "OFF");
  writeLcdRow(2, line);

  // Row 3: Mode & Live Connectivity/Sync Banner -> "Mode:AUTO WiFi:OK   "
  const char* rightStatus = "WiFi:OFF";
  if (millis() < bannerUntilMs) {
    rightStatus = statusBanner;
  } else if (!cfgWifiValid) {
    rightStatus = "NoWiFiCfg";
  } else if (WiFi.status() == WL_CONNECTED) {
#if ENABLE_BLYNK
    if (cfgBlynkValid && Blynk.connected()) {
      rightStatus = "Cloud:OK";
    } else
#endif
    {
      rightStatus = "WiFi:OK";
    }
  }
  snprintf(line, sizeof(line), "Mode:%-4s %-10s", autoMode ? "AUTO" : "MAN", rightStatus);
  writeLcdRow(3, line);
}

// ============================================================================
// NON-BLOCKING WIFI CONNECTION & OFFLINE FALLBACK
// ============================================================================
void maintainWifi() {
  if (!cfgWifiValid) return;

#if ENABLE_ARDUINO_CLOUD
  if (cfgArduinoValid) {
    // ArduinoIoTPreferredConnection manages WiFi when Arduino Cloud is enabled
    return;
  }
#endif

  if (WiFi.status() == WL_CONNECTED) return;

  unsigned long now = millis();
  if (now - lastWifiRetryMs >= INTERVAL_WIFI_RETRY_MS) {
    lastWifiRetryMs = now;
    Serial.printf("[WiFi] Connecting to \"%s\"...\n", WIFI_SSID);
    WiFi.disconnect(false);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

#if ENABLE_LORA_FALLBACK
void sendLoraOfflinePacket() {
  if (!loraReady) return;
  LoRa.beginPacket();
  LoRa.printf("{\"t\":%.1f,\"h\":%.1f,\"l\":%d,\"lamp\":%d,\"fan\":%d,\"auto\":%d}",
              temperatureC, humidityPct, lightPercent,
              lampState ? 1 : 0, fanState ? 1 : 0, autoMode ? 1 : 0);
  LoRa.endPacket();
  Serial.println("[LoRa] Broadcasted offline telemetry packet.");
}
#endif

// ============================================================================
// CLOUD 1: GOOGLE SHEETS LOGGING (VIA GOOGLE APPS SCRIPT HTTPS WEB APP)
// ============================================================================
void logToGoogleSheets() {
#if ENABLE_GOOGLE_SHEETS
  if (!cfgSheetsValid) return;

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[Sheets] Skipped: WiFi not connected.");
#if ENABLE_LORA_FALLBACK
    sendLoraOfflinePacket();
#endif
    return;
  }

  setStatusBanner("GS:Sending", 4000);
  updateLcdDisplay();

  // Build URL query string for Google Apps Script doGet(e)
  String url = String(GOOGLE_SCRIPT_URL) +
               "?temp="   + String(dhtValid ? temperatureC : 0.0f, 1) +
               "&hum="    + String(dhtValid ? humidityPct  : 0.0f, 1) +
               "&light="  + String(lightPercent) +
               "&ldrRaw=" + String(ldrRawValue) +
               "&cond="   + String(getLightCondition()) +
               "&lamp="   + String(lampState ? "ON" : "OFF") +
               "&fan="    + String(fanState  ? "ON" : "OFF") +
               "&mode="   + String(autoMode  ? "AUTO" : "MANUAL");

  WiFiClientSecure client;
  client.setInsecure(); // Accept Google Apps Script TLS certificate without manual root CA pin

  HTTPClient http;
  // Google Apps Script responds with HTTP 302 redirect to script.googleusercontent.com
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(10000);

  Serial.println("[Sheets] Appending row to Google Sheets...");
  if (http.begin(client, url)) {
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      payload.trim();
      Serial.printf("[Sheets] HTTP %d -> %s\n", httpCode, payload.c_str());
      if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) {
        setStatusBanner("GS:Logged!", 3500);
      } else {
        setStatusBanner("GS:ErrCode", 3500);
      }
    } else {
      Serial.printf("[Sheets] Request failed: %s\n", http.errorToString(httpCode).c_str());
      setStatusBanner("GS:Failed", 3500);
    }
    http.end();
  } else {
    Serial.println("[Sheets] Unable to initialize HTTPS client.");
    setStatusBanner("GS:InitErr", 3500);
  }
#endif
}

// ============================================================================
// CLOUD 2: BLYNK IOT (DASHBOARD GAUGES + MANUAL/AUTO RELAY SWITCHES)
// ============================================================================
#if ENABLE_BLYNK
BLYNK_CONNECTED() {
  Serial.println("[Blynk] Connected to Blynk Cloud!");
  setStatusBanner("Blynk:OK!", 3000);
  syncBlynkControls();
  pushBlynkTelemetry();
}

// Virtual Pin V3: Auto Mode Switch (1 = AUTO, 0 = MANUAL)
BLYNK_WRITE(V3) {
  bool requestedAuto = (param.asInt() != 0);
  setAutoMode(requestedAuto, "Blynk(V3)");
}

// Virtual Pin V4: LED Lamp Relay Switch (1 = ON, 0 = OFF)
BLYNK_WRITE(V4) {
  bool turnOn = (param.asInt() != 0);
  setManualRelay(true, turnOn, "Blynk(V4)");
}

// Virtual Pin V5: DC Fan Relay Switch (1 = ON, 0 = OFF)
BLYNK_WRITE(V5) {
  bool turnOn = (param.asInt() != 0);
  setManualRelay(false, turnOn, "Blynk(V5)");
}

void syncBlynkControls() {
  if (!cfgBlynkValid || !Blynk.connected()) return;
  Blynk.virtualWrite(V3, autoMode  ? 1 : 0);
  Blynk.virtualWrite(V4, lampState ? 1 : 0);
  Blynk.virtualWrite(V5, fanState  ? 1 : 0);
}

void pushBlynkTelemetry() {
  if (!cfgBlynkValid || !Blynk.connected()) return;
  if (dhtValid) {
    Blynk.virtualWrite(V0, temperatureC);
    Blynk.virtualWrite(V1, humidityPct);
  }
  Blynk.virtualWrite(V2, lightPercent);
  Blynk.virtualWrite(V6, getLightCondition());
}
#endif

// ============================================================================
// CLOUD 3: THINGSPEAK (6-CHANNEL IOT ANALYTICS)
// ============================================================================
void pushToThingSpeak() {
#if ENABLE_THINGSPEAK
  if (!cfgThingSpeakValid || WiFi.status() != WL_CONNECTED) return;

  String url = String("http://api.thingspeak.com/update?api_key=") + THINGSPEAK_WRITE_API_KEY +
               "&field1=" + String(dhtValid ? temperatureC : 0.0f, 1) +
               "&field2=" + String(dhtValid ? humidityPct  : 0.0f, 1) +
               "&field3=" + String(lightPercent) +
               "&field4=" + String(lampState ? 1 : 0) +
               "&field5=" + String(fanState  ? 1 : 0) +
               "&field6=" + String(autoMode  ? 1 : 0);

  HTTPClient http;
  http.setTimeout(5000);
  if (http.begin(url)) {
    int httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) {
      String entryId = http.getString();
      entryId.trim();
      Serial.printf("[ThingSpeak] Channel updated (Entry #%s)\n", entryId.c_str());
    } else {
      Serial.printf("[ThingSpeak] Update failed, HTTP %d\n", httpCode);
    }
    http.end();
  }
#endif
}

// ============================================================================
// CLOUD 4: FIREBASE REALTIME DATABASE (BIDIRECTIONAL JSON TELEMETRY & CONTROL)
// ============================================================================
#if ENABLE_FIREBASE
// Lightweight JSON boolean parser (no heavy external JSON library required)
bool parseJsonBoolKey(const String& json, const char* key, bool& outValue) {
  String pattern = String("\"") + key + "\"";
  int keyIdx = json.indexOf(pattern);
  if (keyIdx < 0) return false;

  int colonIdx = json.indexOf(':', keyIdx + pattern.length());
  if (colonIdx < 0) return false;

  int pos = colonIdx + 1;
  while (pos < (int)json.length() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n' || json[pos] == '\r')) {
    pos++;
  }
  if (json.substring(pos).startsWith("true") || json.substring(pos).startsWith("1")) {
    outValue = true;
    return true;
  }
  if (json.substring(pos).startsWith("false") || json.substring(pos).startsWith("0")) {
    outValue = false;
    return true;
  }
  return false;
}

String buildFirebaseUrl(const char* path) {
  String base = String(FIREBASE_DATABASE_URL);
  if (base.endsWith("/")) {
    base.remove(base.length() - 1);
  }
  String url = base + String(path);
  if (strlen(FIREBASE_DATABASE_SECRET) > 0) {
    url += "?auth=" + String(FIREBASE_DATABASE_SECRET);
  }
  return url;
}

void pushFirebaseControlNode(WiFiClientSecure& client) {
  HTTPClient http;
  http.setTimeout(5000);
  String ctrlUrl = buildFirebaseUrl("/smart_env/control.json");
  if (http.begin(client, ctrlUrl)) {
    http.addHeader("Content-Type", "application/json");
    char json[96];
    snprintf(json, sizeof(json),
             "{\"autoMode\":%s,\"lamp\":%s,\"fan\":%s}",
             autoMode  ? "true" : "false",
             lampState ? "true" : "false",
             fanState  ? "true" : "false");
    int code = http.PUT((uint8_t*)json, strlen(json));
    if (code >= 200 && code < 300) {
      firebaseControlDirty = false;
    }
    http.end();
  }
}
#endif

void syncFirebase() {
#if ENABLE_FIREBASE
  if (!cfgFirebaseValid || WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();

  // 1. Synchronize /smart_env/control.json (Bidirectional Cloud Override)
  if (!firebaseInitialized) {
    HTTPClient http;
    http.setTimeout(5000);
    if (http.begin(client, buildFirebaseUrl("/smart_env/control.json"))) {
      int code = http.GET();
      if (code == HTTP_CODE_OK) {
        String body = http.getString();
        body.trim();
        http.end();
        if (body == "null" || body.length() < 2) {
          pushFirebaseControlNode(client);
        }
        firebaseInitialized = true;
      } else {
        http.end();
      }
    }
  } else if (firebaseControlDirty) {
    pushFirebaseControlNode(client);
  } else {
    HTTPClient http;
    http.setTimeout(5000);
    if (http.begin(client, buildFirebaseUrl("/smart_env/control.json"))) {
      int code = http.GET();
      if (code == HTTP_CODE_OK) {
        String body = http.getString();
        http.end();

        bool fbAuto = autoMode;
        bool fbLamp = lampState;
        bool fbFan  = fanState;

        bool hasAuto = parseJsonBoolKey(body, "autoMode", fbAuto);
        bool hasLamp = parseJsonBoolKey(body, "lamp", fbLamp);
        bool hasFan  = parseJsonBoolKey(body, "fan", fbFan);

        if (hasAuto && fbAuto != autoMode) {
          setAutoMode(fbAuto, "Firebase");
        }
        if (!autoMode) {
          if (hasLamp && fbLamp != lampState) {
            setManualRelay(true, fbLamp, "Firebase");
          }
          if (hasFan && fbFan != fanState) {
            setManualRelay(false, fbFan, "Firebase");
          }
        }
      } else {
        http.end();
      }
    }
  }

  // 2. Upload live sensor & relay snapshot to /smart_env/telemetry.json
  HTTPClient http;
  http.setTimeout(5000);
  if (http.begin(client, buildFirebaseUrl("/smart_env/telemetry.json"))) {
    http.addHeader("Content-Type", "application/json");
    char payload[256];
    snprintf(payload, sizeof(payload),
             "{\"temperatureC\":%.1f,\"humidityPct\":%.1f,\"dhtValid\":%s,"
             "\"lightPct\":%d,\"ldrRaw\":%d,\"lightCondition\":\"%s\","
             "\"lampOn\":%s,\"fanOn\":%s,\"autoMode\":%s,"
             "\"wifiRssi\":%d,\"uptimeSec\":%lu}",
             dhtValid ? temperatureC : 0.0f,
             dhtValid ? humidityPct  : 0.0f,
             dhtValid ? "true" : "false",
             lightPercent,
             ldrRawValue,
             getLightCondition(),
             lampState ? "true" : "false",
             fanState  ? "true" : "false",
             autoMode  ? "true" : "false",
             WiFi.RSSI(),
             millis() / 1000UL);

    int code = http.PUT((uint8_t*)payload, strlen(payload));
    if (code < 200 || code >= 300) {
      Serial.printf("[Firebase] Telemetry PUT error, HTTP %d\n", code);
    }
    http.end();
  }
#endif
}

// ============================================================================
// CLOUD 5: ARDUINO IOT CLOUD CALLBACKS (WHEN ENABLE_ARDUINO_CLOUD == 1)
// ============================================================================
#if ENABLE_ARDUINO_CLOUD
void initArduinoCloudProperties() {
  ArduinoCloud.setBoardId(ARDUINO_DEVICE_LOGIN_NAME);
  ArduinoCloud.setSecretDeviceKey(ARDUINO_DEVICE_SECRET_KEY);

  ArduinoCloud.addProperty(cloudTemperature, READ, 5 * SECONDS, NULL);
  ArduinoCloud.addProperty(cloudHumidity, READ, 5 * SECONDS, NULL);
  ArduinoCloud.addProperty(cloudLightPercent, READ, 5 * SECONDS, NULL);
  ArduinoCloud.addProperty(cloudAutoMode, READWRITE, ON_CHANGE, onCloudAutoModeChange);
  ArduinoCloud.addProperty(cloudLampSwitch, READWRITE, ON_CHANGE, onCloudLampSwitchChange);
  ArduinoCloud.addProperty(cloudFanSwitch, READWRITE, ON_CHANGE, onCloudFanSwitchChange);
}

void onCloudAutoModeChange() {
  setAutoMode(cloudAutoMode, "ArduinoCloud");
}

void onCloudLampSwitchChange() {
  setManualRelay(true, cloudLampSwitch, "ArduinoCloud");
}

void onCloudFanSwitchChange() {
  setManualRelay(false, cloudFanSwitch, "ArduinoCloud");
}
#endif

// ============================================================================
// SERIAL MONITOR DIAGNOSTICS & INTERACTIVE LAB COMMANDS
// ============================================================================
void printSystemSummary() {
  Serial.println("------------------------------------------------------------");
  Serial.printf("DHT22      : %s (Temp: %.1f C | Hum: %.1f %%)\n",
                dhtValid ? "OK" : "ERROR", temperatureC, humidityPct);
  Serial.printf("LDR Sensor : %d %% [%s] (Raw ADC1: %d / 4095)\n",
                lightPercent, getLightCondition(), ldrRawValue);
  Serial.printf("Relays     : Mode=%s | LED Lamp=%s | DC Fan=%s\n",
                autoMode ? "AUTO" : "MANUAL",
                lampState ? "ON" : "OFF",
                fanState  ? "ON" : "OFF");
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WiFi       : Connected (%s, RSSI %d dBm)\n",
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    Serial.println("WiFi       : Disconnected (Offline Auto Control Active)");
  }
  Serial.println("Commands   : [A]=Auto [M]=Manual [L1/L0]=Lamp [F1/F0]=Fan [G]=Log Sheet [S]=Status");
  Serial.println("------------------------------------------------------------");
}

void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.length() == 0) return;

  if (cmd == "A") {
    setAutoMode(true, "Serial");
  } else if (cmd == "M") {
    setAutoMode(false, "Serial");
  } else if (cmd == "L1") {
    setManualRelay(true, true, "Serial");
  } else if (cmd == "L0") {
    setManualRelay(true, false, "Serial");
  } else if (cmd == "F1") {
    setManualRelay(false, true, "Serial");
  } else if (cmd == "F0") {
    setManualRelay(false, false, "Serial");
  } else if (cmd == "G") {
    Serial.println("[Serial] Triggering immediate Google Sheets log...");
    logToGoogleSheets();
  } else if (cmd == "S") {
    printSystemSummary();
  } else {
    Serial.printf("[Serial] Unknown command '%s'. Use A, M, L1, L0, F1, F0, G, or S.\n", cmd.c_str());
  }
}

// ============================================================================
// ARDUINO SETUP
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n============================================================");
  Serial.println("  ESP32 Smart Environment & Multi-Cloud Controller Booting");
  Serial.println("============================================================");

  // 1. Pre-bias relay pins OFF BEFORE switching to OUTPUT to prevent boot chatter
  writeRelayPin(PIN_RELAY_LAMP, false);
  pinMode(PIN_RELAY_LAMP, OUTPUT);
  writeRelayPin(PIN_RELAY_FAN, false);
  pinMode(PIN_RELAY_FAN, OUTPUT);

  // 2. Configure ADC1 for LDR Module and initialize DHT22
  pinMode(PIN_LDR_DO, INPUT);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  dht.begin();

  // 3. Initialize I2C Bus & 20x4 Character LCD
  for (int r = 0; r < LCD_ROWS; r++) {
    lcdCache[r][0] = '\0';
  }
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  scanI2CBusForLcd();

  lcd.init();
  lcd.backlight();
  lcd.createChar(1, DEGREE_CHAR_BITMAP);

  writeLcdRow(0, "ESP32 Smart Env Sys");
  writeLcdRow(1, "DHT22 + LDR + Relays");
  writeLcdRow(2, "Cloud + GoogleSheet");
  writeLcdRow(3, "Initializing...");

  // 4. Optional Item 10: SX1278 LoRa Offline Radio Module
#if ENABLE_LORA_FALLBACK
  LoRa.setPins(PIN_LORA_SS, PIN_LORA_RST, PIN_LORA_DIO0);
  if (LoRa.begin(LORA_FREQUENCY_HZ)) {
    loraReady = true;
    Serial.println("[LoRa] Offline transceiver initialized.");
  } else {
    Serial.println("[LoRa] Warning: LoRa module not detected.");
  }
#endif

  // 5. Validate configured credentials (skip unconfigured placeholders cleanly)
  cfgWifiValid       = hasRealCredential(WIFI_SSID);
  cfgSheetsValid     = ENABLE_GOOGLE_SHEETS && hasRealCredential(GOOGLE_SCRIPT_URL);
  cfgBlynkValid      = ENABLE_BLYNK         && hasRealCredential(BLYNK_AUTH_TOKEN);
  cfgThingSpeakValid = ENABLE_THINGSPEAK    && hasRealCredential(THINGSPEAK_WRITE_API_KEY);
  cfgFirebaseValid   = ENABLE_FIREBASE      && hasRealCredential(FIREBASE_DATABASE_URL);
  cfgArduinoValid    = ENABLE_ARDUINO_CLOUD && hasRealCredential(ARDUINO_DEVICE_SECRET_KEY);

  Serial.printf("[Config] WiFi:%s | Sheets:%s | Blynk:%s | ThingSpeak:%s | Firebase:%s | ArduinoCloud:%s\n",
                cfgWifiValid       ? "READY" : "SKIP",
                cfgSheetsValid     ? "READY" : "SKIP",
                cfgBlynkValid      ? "READY" : "SKIP",
                cfgThingSpeakValid ? "READY" : "SKIP",
                cfgFirebaseValid   ? "READY" : "SKIP",
                cfgArduinoValid    ? "READY" : "SKIP");

  // 6. Start WiFi (Non-blocking so sensors, LCD, and relays work even offline!)
  WiFi.mode(WIFI_STA);
  if (cfgWifiValid) {
#if ENABLE_ARDUINO_CLOUD
    if (cfgArduinoValid) {
      initArduinoCloudProperties();
      ArduinoCloud.begin(ArduinoIoTPreferredConnection);
    } else
#endif
    {
      Serial.printf("[WiFi] Connecting to \"%s\"...\n", WIFI_SSID);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      lastWifiRetryMs = millis();
    }
  } else {
    Serial.println("[WiFi] Placeholder SSID detected -> Running in local/offline mode.");
  }

#if ENABLE_BLYNK
  if (cfgBlynkValid) {
    Blynk.config(BLYNK_AUTH_TOKEN); // Non-blocking Blynk setup
  }
#endif

  // Perform initial sensor read & LCD refresh
  delay(800);
  for (int r = 0; r < LCD_ROWS; r++) {
    lcdCache[r][0] = '\0';
  }
  readSensors();
  updateLcdDisplay();
  printSystemSummary();
}

// ============================================================================
// ARDUINO MAIN LOOP (100% NON-BLOCKING)
// ============================================================================
void loop() {
  unsigned long now = millis();

  // 1. Handle interactive Serial Monitor commands
  handleSerialCommands();

  // 2. Maintain WiFi connection in the background
  maintainWifi();

  // 3. Service real-time Cloud daemons (Blynk & Arduino IoT Cloud)
#if ENABLE_ARDUINO_CLOUD
  if (cfgArduinoValid) {
    ArduinoCloud.update();
  }
#endif

#if ENABLE_BLYNK
  if (cfgBlynkValid && WiFi.status() == WL_CONNECTED) {
    if (Blynk.connected()) {
      Blynk.run();
    } else if (now - lastBlynkConnMs >= 15000UL) {
      lastBlynkConnMs = now;
      Serial.println("[Blynk] Attempting non-blocking cloud connection...");
      Blynk.connect(1500);
    }
  }
#endif

  // 4. Read DHT22 & LDR sensors + run Automatic Relay logic
  if (now - lastSensorMs >= INTERVAL_SENSOR_MS) {
    lastSensorMs = now;
    readSensors();
  }

  // 5. Update 20x4 I2C LCD
  if (now - lastLcdMs >= INTERVAL_LCD_MS) {
    lastLcdMs = now;
    updateLcdDisplay();
  }

  // 6. Push Blynk telemetry gauges
#if ENABLE_BLYNK
  if (cfgBlynkValid && (now - lastBlynkPushMs >= INTERVAL_BLYNK_PUSH_MS)) {
    lastBlynkPushMs = now;
    pushBlynkTelemetry();
  }
#endif

  // 7. Sync Firebase Realtime Database (Telemetry + Remote Relay Control)
#if ENABLE_FIREBASE
  if (cfgFirebaseValid && (now - lastFirebaseMs >= INTERVAL_FIREBASE_MS)) {
    lastFirebaseMs = now;
    syncFirebase();
  }
#endif

  // 8. Push ThingSpeak analytics channel
#if ENABLE_THINGSPEAK
  if (cfgThingSpeakValid && (now - lastThingSpeakMs >= INTERVAL_THINGSPEAK_MS)) {
    lastThingSpeakMs = now;
    pushToThingSpeak();
  }
#endif

  // 9. Append row to Google Sheets
#if ENABLE_GOOGLE_SHEETS
  if (cfgSheetsValid && (now - lastSheetsLogMs >= INTERVAL_SHEETS_LOG_MS)) {
    lastSheetsLogMs = now;
    logToGoogleSheets();
  }
#endif
}
