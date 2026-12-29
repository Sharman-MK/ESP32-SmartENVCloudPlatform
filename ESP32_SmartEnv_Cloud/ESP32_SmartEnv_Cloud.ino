// Blynk IoT Credentials (MUST appear before <BlynkSimpleEsp32.h>)
#define BLYNK_TEMPLATE_ID   "TMPL68qnfeq_C"
#define BLYNK_TEMPLATE_NAME "ESP32 Home Automation "
#define BLYNK_AUTH_TOKEN    "GCpqNk8PODnfv9sGSPTZPqlu3Z2djQCD"

// ThingSpeak Write API Key (Updates every 15s - ThingSpeak free-tier minimum)
#define THINGSPEAK_API_KEY  "O3VELJLRQN36OVX2"

#include <Wire.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <BlynkSimpleEsp32.h>
#include <U8g2lib.h>
#include <DHT.h>
#include "dashboard_html.h"

// Pin Definitions
#define PIN_LDR       36    // Analog input (VP)
#define PIN_DHT       32    // DHT22 Data
#define PIN_RELAY_1   13    // Relay IN1 (R1)
#define PIN_RELAY_2   12    // Relay IN2 (R2)
#define PIN_BTN_1     16    // Button 1 -> GND
#define PIN_BTN_2     17    // Button 2 -> GND

// Relay Logic (Active-LOW: LOW = ON, HIGH = OFF)
#define RELAY_ON      LOW
#define RELAY_OFF     HIGH

/*
 * Blynk Virtual Pin Map (Matches Template TMPL68qnfeq_C "ESP32 Home Automation "):
 *   V0 : Switch 1 (Relay 1 / Pin 13) - Integer (0 to 1)
 *   V1 : Switch 2 (Relay 2 / Pin 12) - Integer (0 to 1)
 *   V2 : Temperature (°C)            - Double  (0 to 50)
 *   V3 : Humidity (%)                - Integer (0 to 100)
 *   V4 : Ambient Light (LDR Raw)     - Double  (0 to 4095)
 *
 * ThingSpeak Channel Fields (Write Key: O3VELJLRQN36OVX2):
 *   Field 1: Temperature (°C) | Field 2: Humidity (%) | Field 3: LDR Raw
 *   Field 4: Relay 1 (0/1)    | Field 5: Relay 2 (0/1)
 */

int ldrThreshold = 2000;    // 0 - 4095 (above = R1 ON, below = R1 OFF)
float tempThreshold = 25.0; // °C (above = R2 ON, below = R2 OFF)

DHT dht(PIN_DHT, DHT22);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
WiFiMulti wifiMulti;
WebServer server(80);

bool r1State = false, r2State = false;
bool lastLdrHigh = false, lastTempHigh = false;
bool firstLdrRead = true, firstTempRead = true;
bool oledDirty = true, lastWifiUp = false;
int lastLdr = 0;
uint32_t btn1Count = 0, btn2Count = 0;
float lastTemp = NAN, lastHum = NAN;
unsigned long lastBtn1Ms = 0, lastBtn2Ms = 0;
unsigned long lastBlynkTryMs = 0, lastThingSpeakMs = 0;

void syncBlynkRelays() {
  if (Blynk.connected()) {
    Blynk.virtualWrite(V0, r1State ? 1 : 0);
    Blynk.virtualWrite(V1, r2State ? 1 : 0);
  }
}

void updateRelays() {
  digitalWrite(PIN_RELAY_1, r1State ? RELAY_ON : RELAY_OFF);
  digitalWrite(PIN_RELAY_2, r2State ? RELAY_ON : RELAY_OFF);
}

// Blynk Cloud Switch Callbacks (V0 = Switch 1 / R1, V1 = Switch 2 / R2)
BLYNK_CONNECTED() {
  Serial.println("[Blynk] Connected to sgp1.blynk.cloud!");
  syncBlynkRelays();
  oledDirty = true;
}

BLYNK_WRITE(V0) {
  r1State = (param.asInt() != 0);
  updateRelays();
  oledDirty = true;
  Serial.printf("[Blynk] Switch 1 (V0) -> R1 %s\n", r1State ? "ON" : "OFF");
}

BLYNK_WRITE(V1) {
  r2State = (param.asInt() != 0);
  updateRelays();
  oledDirty = true;
  Serial.printf("[Blynk] Switch 2 (V1) -> R2 %s\n", r2State ? "ON" : "OFF");
}

void pushBlynkLive() {
  if (!Blynk.connected()) return;
  if (!isnan(lastTemp) && !isnan(lastHum)) {
    float tClamped = constrain(lastTemp, 0.0f, 50.0f);
    int hClamped   = constrain((int)roundf(lastHum), 0, 100);
    Blynk.virtualWrite(V2, tClamped);
    Blynk.virtualWrite(V3, hClamped);
  }
  Blynk.virtualWrite(V4, constrain(lastLdr, 0, 4095));
}

void pushThingSpeak() {
  if (WiFi.status() != WL_CONNECTED) return;
  bool dhtOk = !isnan(lastTemp) && !isnan(lastHum);
  String url = String("http://api.thingspeak.com/update?api_key=") + THINGSPEAK_API_KEY +
               "&field1=" + String(dhtOk ? lastTemp : 0.0f, 1) +
               "&field2=" + String(dhtOk ? lastHum  : 0.0f, 1) +
               "&field3=" + String(lastLdr) +
               "&field4=" + String(r1State ? 1 : 0) +
               "&field5=" + String(r2State ? 1 : 0);

  HTTPClient http;
  http.setTimeout(2000);
  if (http.begin(url)) {
    int code = http.GET();
    if (code == 200) {
      Serial.printf("[ThingSpeak] Updated entry #%s\n", http.getString().c_str());
    }
    http.end();
  }
}

void drawOled(float temp, float hum, int ldr) {
  u8g2.clearBuffer();
  u8g2.setFontPosTop();
  u8g2.setFont(u8g2_font_6x10_tf);

  u8g2.drawUTF8(2, 1, "ESP32 Monitor");
  if (Blynk.connected()) {
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawUTF8(92, 2, "BLYNK");
    u8g2.setFont(u8g2_font_6x10_tf);
  }
  u8g2.drawLine(0, 11, 127, 11);

  char buf[32];
  if (isnan(temp) || isnan(hum)) {
    u8g2.drawUTF8(2, 15, "DHT22: Error");
  } else {
    snprintf(buf, sizeof(buf), "T:%.1fC  H:%.0f%%", temp, hum);
    u8g2.drawUTF8(2, 15, buf);
  }

  snprintf(buf, sizeof(buf), "LDR: %d (%s)", ldr, (ldr > ldrThreshold) ? "HIGH" : "LOW");
  u8g2.drawUTF8(2, 28, buf);

  snprintf(buf, sizeof(buf), "R1:%s", r1State ? "ON " : "OFF");
  u8g2.drawUTF8(2, 39, buf);

  snprintf(buf, sizeof(buf), "R2:%s", r2State ? "ON " : "OFF");
  u8g2.drawUTF8(68, 39, buf);

  // Small non-overlapping IP at bottom (Online UTS Wi-Fi IP if connected, else Offline AP IP)
  u8g2.setFont(u8g2_font_5x7_tf);
  if (WiFi.status() == WL_CONNECTED) {
    snprintf(buf, sizeof(buf), "IP:%s", WiFi.localIP().toString().c_str());
  } else {
    snprintf(buf, sizeof(buf), "AP:%s", WiFi.softAPIP().toString().c_str());
  }
  u8g2.drawUTF8(2, 55, buf);

  u8g2.sendBuffer();
}

void sendCors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Private-Network", "true");
  server.sendHeader("Cache-Control", "no-store");
}

void sendStatusJson() {
  sendCors();
  String ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  int lightPct = constrain(map(lastLdr, 0, 4095, 0, 100), 0, 100);
  int lightThPct = constrain(map(ldrThreshold, 0, 4095, 0, 100), 1, 99);
  bool dhtOk = !isnan(lastTemp) && !isnan(lastHum);
  String json = "{\"ip\":\"" + ip + "\",\"rssi\":" + String(WiFi.RSSI()) +
                ",\"blynk\":" + String(Blynk.connected() ? "true" : "false") +
                ",\"temperatureC\":" + String(dhtOk ? lastTemp : 0.0f, 1) +
                ",\"humidityPct\":" + String(dhtOk ? lastHum : 0.0f, 1) +
                ",\"dhtValid\":" + String(dhtOk ? "true" : "false") +
                ",\"lightPct\":" + String(lightPct) +
                ",\"ldrRaw\":" + String(lastLdr) +
                ",\"r1On\":" + String(r1State ? "true" : "false") +
                ",\"r2On\":" + String(r2State ? "true" : "false") +
                ",\"tempThreshold\":" + String(tempThreshold, 1) +
                ",\"lightThreshold\":" + String(lightThPct) +
                ",\"btn1Count\":" + String(btn1Count) +
                ",\"btn2Count\":" + String(btn2Count) + "}";
  server.send(200, "application/json", json);
}

void handleApiControl() {
  if (server.hasArg("r1")) {
    String v = server.arg("r1");
    r1State = (v == "toggle") ? !r1State : (v == "1" || v == "true");
  }
  if (server.hasArg("r2")) {
    String v = server.arg("r2");
    r2State = (v == "toggle") ? !r2State : (v == "1" || v == "true");
  }
  if (server.hasArg("tempThresh")) tempThreshold = server.arg("tempThresh").toFloat();
  if (server.hasArg("lightThresh")) ldrThreshold = map(server.arg("lightThresh").toInt(), 0, 100, 0, 4095);
  updateRelays();
  syncBlynkRelays();
  oledDirty = true;
  sendStatusJson();
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_RELAY_1, OUTPUT);
  pinMode(PIN_RELAY_2, OUTPUT);
  updateRelays();

  pinMode(PIN_BTN_1, INPUT_PULLUP);
  pinMode(PIN_BTN_2, INPUT_PULLUP);

  Wire.begin(21, 22);
  Wire.setClock(100000);
  u8g2.begin();
  u8g2.setPowerSave(0);
  dht.begin();

  // Dual mode: Offline AP (192.168.4.1) + Auto-connect to any UTS Wi-Fi
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("ESP32_Monitor", "12345678");

  wifiMulti.addAP("UTS-Staff",   "st@ffUT$");
  wifiMulti.addAP("UTS-AS2",     "as21@UT$");
  wifiMulti.addAP("UTS-FT",      "ft11@UT$");
  wifiMulti.addAP("UTS-Library", "library@UT$");
  wifiMulti.addAP("UTS-RSA",     "rsa1@UT$");
  wifiMulti.addAP("UTS-Admin",   "admin@UT$");
  wifiMulti.addAP("UTS-AS",      "as11@UT$");
  wifiMulti.addAP("UTS-BE",      "be11@UT$");
  wifiMulti.addAP("UTS-CE",      "ce11@UT$");
  wifiMulti.addAP("UTS-CE2",     "ce21@UT$");
  wifiMulti.addAP("UniCity Hostel 2", "hostel1234");
  wifiMulti.run();

  // Non-blocking Blynk setup directly to regional server (does not stall offline mode!)
  Blynk.config(BLYNK_AUTH_TOKEN, "sgp1.blynk.cloud", 80);

  server.on("/", []() { sendCors(); server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/api/status", HTTP_GET, sendStatusJson);
  server.on("/api/control", HTTP_GET, handleApiControl);
  server.on("/api/control", HTTP_OPTIONS, []() { sendCors(); server.send(204); });
  server.begin();

  Serial.printf("Offline AP IP: %s\n", WiFi.softAPIP().toString().c_str());
}

void loop() {
  unsigned long now = millis();
  server.handleClient();

  static unsigned long lastWifiTryMs = 0;
  if (WiFi.status() != WL_CONNECTED && now - lastWifiTryMs >= 10000) {
    lastWifiTryMs = now;
    wifiMulti.run();
  }

  bool wifiUp = (WiFi.status() == WL_CONNECTED);
  if (wifiUp != lastWifiUp) {
    lastWifiUp = wifiUp;
    oledDirty = true;
    if (wifiUp) {
      MDNS.begin("esp32");
      MDNS.addService("http", "tcp", 80);
      Serial.printf("Online WiFi IP: %s (or http://esp32.local)\n", WiFi.localIP().toString().c_str());
      Blynk.connect(3000);
      lastBlynkTryMs = now;
    }
  }

  // Service Blynk non-blockingly when Wi-Fi is online
  if (wifiUp) {
    if (Blynk.connected()) {
      Blynk.run();
    } else if (now - lastBlynkTryMs >= 10000) {
      lastBlynkTryMs = now;
      Blynk.connect(3000);
    }
  }

  // Button 1 (Pin 16): Toggle Relay 1 anytime
  if (digitalRead(PIN_BTN_1) == LOW && now - lastBtn1Ms > 250) {
    lastBtn1Ms = now;
    btn1Count++;
    r1State = !r1State;
    updateRelays();
    syncBlynkRelays();
    oledDirty = true;
  }

  // Button 2 (Pin 17): Toggle Relay 2 anytime
  if (digitalRead(PIN_BTN_2) == LOW && now - lastBtn2Ms > 250) {
    lastBtn2Ms = now;
    btn2Count++;
    r2State = !r2State;
    updateRelays();
    syncBlynkRelays();
    oledDirty = true;
  }

  // Read & display sensor data every 1 second (1000 ms)
  static unsigned long lastReadMs = 0;
  if (now - lastReadMs >= 1000) {
    lastReadMs = now;

    int ldr = analogRead(PIN_LDR);
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    bool relayChanged = false;
    bool ldrHigh = (ldr > ldrThreshold);
    if (firstLdrRead || ldrHigh != lastLdrHigh) {
      lastLdrHigh = ldrHigh;
      r1State = ldrHigh;
      firstLdrRead = false;
      relayChanged = true;
    }

    if (!isnan(temp)) {
      bool tempHigh = (temp > tempThreshold);
      if (firstTempRead || tempHigh != lastTempHigh) {
        lastTempHigh = tempHigh;
        r2State = tempHigh;
        firstTempRead = false;
        relayChanged = true;
      }
    }

    lastLdr = ldr;
    lastTemp = temp;
    lastHum = hum;
    oledDirty = true;

    updateRelays();
    if (relayChanged) syncBlynkRelays();
    pushBlynkLive(); // Live 1-second sensor sync (V2=Temp, V3=Hum, V4=Light)

    Serial.printf("LDR:%d | T:%.1fC | H:%.0f%% | R1:%s | R2:%s | Blynk:%s\n",
                  ldr, temp, hum,
                  r1State ? "ON" : "OFF",
                  r2State ? "ON" : "OFF",
                  Blynk.connected() ? "OK" : "OFF");
  }

  // Push to ThingSpeak every 15 seconds (ThingSpeak free-tier minimum interval)
  if (wifiUp && (lastThingSpeakMs == 0 || (now - lastThingSpeakMs >= 15000))) {
    if (lastLdr > 0 || !isnan(lastTemp)) {
      lastThingSpeakMs = now;
      pushThingSpeak();
    }
  }

  if (oledDirty) {
    oledDirty = false;
    drawOled(lastTemp, lastHum, lastLdr);
  }
}
