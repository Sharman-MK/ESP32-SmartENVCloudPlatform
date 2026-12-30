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
 * Blynk Virtual Pins (Buttons Only):
 *   V0 : Button / Switch 1 (Relay 1 / Pin 13) - 0 or 1
 *   V1 : Button / Switch 2 (Relay 2 / Pin 12) - 0 or 1
 *
 * ThingSpeak Channel Fields (Write Key: O3VELJLRQN36OVX2):
 *   Field 1: Temperature (°C) | Field 2: Humidity (%) | Field 3: LDR Raw
 *   Field 4: Relay 1 (0/1)    | Field 5: Relay 2 (0/1)
 *
 * Serial Monitor Commands (115200 baud):
 *   LDR <0-4095>  (or LDR <0-100>%)  -> Set LDR threshold for Relay 1 (e.g. LDR 2500)
 *   TEMP <°C>                        -> Set Temp threshold for Relay 2 (e.g. TEMP 26.5)
 *   SET <ldr> <temp>                 -> Set both thresholds at once (e.g. SET 2500 26.5)
 *   AUTO / MANUAL                    -> Switch between Auto Mode (sensors) and Manual Mode (buttons)
 *   STATUS / HELP                    -> Show current mode, thresholds & sensor state
 */

int ldrThreshold = 2000;    // 0 - 4095 (above = R1 ON, below = R1 OFF)
float tempThreshold = 25.0; // °C (above = R2 ON, below = R2 OFF)

DHT dht(PIN_DHT, DHT22);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
WiFiMulti wifiMulti;
WebServer server(80);

bool r1State = false, r2State = false;
bool manualMode = false; // false = AUTO (sensor latch), true = MANUAL (button latch)
bool r1AutoLatched = false, r2AutoLatched = false;
bool oledDirty = true, lastWifiUp = false;
int lastLdr = 0;
uint32_t btn1Count = 0, btn2Count = 0, serialMsgSeq = 0;
String lastSerialMsg = "";
float lastTemp = NAN, lastHum = NAN;
bool btn1Stable = HIGH, btn1LastRaw = HIGH;
bool btn2Stable = HIGH, btn2LastRaw = HIGH;
unsigned long btn1DebMs = 0, btn2DebMs = 0;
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

bool applyAutoSensors() {
  bool prev1 = r1State, prev2 = r2State;
  // Auto Mode latch: once sensor exceeds threshold, relay turns ON and STAYS ON forever
  if (lastLdr > ldrThreshold) r1AutoLatched = true;
  if (!isnan(lastTemp) && lastTemp > tempThreshold) r2AutoLatched = true;

  r1State = r1AutoLatched;
  r2State = r2AutoLatched;
  updateRelays();
  return (r1State != prev1 || r2State != prev2);
}

void applyNewThresholds(bool ldrUpdated, bool tempUpdated) {
  if (ldrUpdated) r1AutoLatched = (lastLdr > ldrThreshold);
  if (tempUpdated) r2AutoLatched = (!isnan(lastTemp) && lastTemp > tempThreshold);
  if (!manualMode) {
    applyAutoSensors();
    syncBlynkRelays();
  }
  oledDirty = true;
}

String processSerialCommand(String raw) {
  raw.trim();
  raw.replace("\"", "'");
  raw.replace("\\", "/");
  if (raw.length() == 0) return "";

  String norm = raw;
  norm.replace('=', ' ');
  norm.replace(':', ' ');
  norm.replace(',', ' ');
  norm.trim();

  String tok[6];
  int nTok = 0, idx = 0;
  while (idx < (int)norm.length() && nTok < 6) {
    while (idx < (int)norm.length() && norm[idx] == ' ') idx++;
    if (idx >= (int)norm.length()) break;
    int end = idx;
    while (end < (int)norm.length() && norm[end] != ' ') end++;
    tok[nTok++] = norm.substring(idx, end);
    idx = end;
  }

  String cmd0 = tok[0];
  cmd0.toUpperCase();

  if (cmd0 == "AUTO") {
    manualMode = false;
    r1AutoLatched = (lastLdr > ldrThreshold);
    r2AutoLatched = (!isnan(lastTemp) && lastTemp > tempThreshold);
    applyAutoSensors();
    syncBlynkRelays();
    oledDirty = true;
    String msg = "[Serial] Switched to AUTO MODE (Latched Sensor Control) -> R1:" + String(r1State ? "ON" : "OFF") +
                 " | R2:" + String(r2State ? "ON" : "OFF");
    Serial.println(msg);
    return msg;
  }

  if (cmd0 == "MANUAL" || cmd0 == "MAN") {
    manualMode = true;
    oledDirty = true;
    String msg = "[Serial] Switched to MANUAL MODE (Button Control)";
    Serial.println(msg);
    return msg;
  }

  if ((cmd0 == "R1" || cmd0 == "R2") && nTok >= 2) {
    String act = tok[1];
    act.toUpperCase();
    manualMode = true;
    if (cmd0 == "R1") {
      r1State = (act == "TOGGLE") ? !r1State : (act == "ON" || act == "1");
    } else {
      r2State = (act == "TOGGLE") ? !r2State : (act == "ON" || act == "1");
    }
    updateRelays();
    syncBlynkRelays();
    oledDirty = true;
    String msg = "[Serial] MANUAL -> " + cmd0 + ":" + String((cmd0 == "R1" ? r1State : r2State) ? "ON" : "OFF");
    Serial.println(msg);
    return msg;
  }

  if (cmd0 == "HELP" || cmd0 == "?" || cmd0 == "STATUS" || cmd0 == "THRESH") {
    String msg = "[Serial] Mode:" + String(manualMode ? "MANUAL" : "AUTO") +
                 " | LDR:" + String(ldrThreshold) +
                 " (" + String(constrain(map(ldrThreshold, 0, 4095, 0, 100), 0, 100)) + "%)" +
                 " | TEMP:" + String(tempThreshold, 1) + "C | Use: LDR <0-4095> | TEMP <C> | AUTO | MANUAL";
    Serial.println(msg);
    return msg;
  }

  bool ldrSet = false, tempSet = false;
  if (cmd0 == "SET" && nTok >= 3) {
    ldrThreshold  = constrain(tok[1].toInt(), 0, 4095);
    tempThreshold = constrain(tok[2].toFloat(), 0.0f, 80.0f);
    ldrSet = true;
    tempSet = true;
  } else {
    for (int i = 0; i + 1 < nTok; i++) {
      String key = tok[i];
      key.toUpperCase();
      String val = tok[i + 1];
      if (key == "LDR" || key == "L" || key == "LIGHT") {
        if (val.endsWith("%")) {
          ldrThreshold = map(constrain(val.toInt(), 0, 100), 0, 100, 0, 4095);
        } else {
          ldrThreshold = constrain(val.toInt(), 0, 4095);
        }
        ldrSet = true;
        i++;
      } else if (key == "TEMP" || key == "T") {
        tempThreshold = constrain(val.toFloat(), 0.0f, 80.0f);
        tempSet = true;
        i++;
      }
    }
  }

  if (ldrSet || tempSet) {
    applyNewThresholds(ldrSet, tempSet);
    String msg = "[Serial] Updated -> ";
    if (ldrSet) {
      msg += "LDR Threshold=" + String(ldrThreshold) +
             " (" + String(constrain(map(ldrThreshold, 0, 4095, 0, 100), 0, 100)) + "%), R1:" +
             (r1State ? "ON" : "OFF");
    }
    if (ldrSet && tempSet) msg += " | ";
    if (tempSet) {
      msg += "Temp Threshold=" + String(tempThreshold, 1) + "C, R2:" +
             (r2State ? "ON" : "OFF");
    }
    Serial.println(msg);
    return msg;
  }

  String err = "[Serial] Unknown '" + raw + "'. Use: LDR <0-4095> | TEMP <C> (e.g. LDR 2500 or TEMP 26.5)";
  Serial.println(err);
  return err;
}

void handleSerialInput() {
  static String rxBuf = "";
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      rxBuf.trim();
      if (rxBuf.length() > 0) {
        Serial.println("> " + rxBuf);
        lastSerialMsg = processSerialCommand(rxBuf);
        serialMsgSeq++;
      }
      rxBuf = "";
    } else if (rxBuf.length() < 96 && c >= 32) {
      rxBuf += c;
    }
  }
}

// Blynk Buttons Only (V0 = Relay 1, V1 = Relay 2)
BLYNK_CONNECTED() {
  syncBlynkRelays();
}

BLYNK_WRITE(V0) {
  bool target = (param.asInt() != 0);
  // Switch to Manual Mode when user toggles V0 in Blynk; stays ON/OFF until changed or Auto Mode
  if (manualMode || target != r1State) {
    manualMode = true;
    r1State = target;
    updateRelays();
    oledDirty = true;
  }
}

BLYNK_WRITE(V1) {
  bool target = (param.asInt() != 0);
  // Switch to Manual Mode when user toggles V1 in Blynk; stays ON/OFF until changed or Auto Mode
  if (manualMode || target != r2State) {
    manualMode = true;
    r2State = target;
    updateRelays();
    oledDirty = true;
  }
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
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawUTF8(102, 2, manualMode ? "MAN" : "AUTO");
  u8g2.setFont(u8g2_font_6x10_tf);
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
                ",\"manualMode\":" + String(manualMode ? "true" : "false") +
                ",\"r1AutoLatched\":" + String(r1AutoLatched ? "true" : "false") +
                ",\"r2AutoLatched\":" + String(r2AutoLatched ? "true" : "false") +
                ",\"tempThreshold\":" + String(tempThreshold, 1) +
                ",\"lightThreshold\":" + String(lightThPct) +
                ",\"ldrThresholdRaw\":" + String(ldrThreshold) +
                ",\"btn1Count\":" + String(btn1Count) +
                ",\"btn2Count\":" + String(btn2Count) +
                ",\"serialSeq\":" + String(serialMsgSeq) +
                ",\"serialMsg\":\"" + lastSerialMsg + "\"}";
  server.send(200, "application/json", json);
}

void handleApiControl() {
  bool ldrUpd = false, tempUpd = false;
  if (server.hasArg("mode")) {
    String m = server.arg("mode");
    m.toLowerCase();
    if (m == "auto") {
      manualMode = false;
      r1AutoLatched = (lastLdr > ldrThreshold);
      r2AutoLatched = (!isnan(lastTemp) && lastTemp > tempThreshold);
      applyAutoSensors();
      syncBlynkRelays();
      oledDirty = true;
    } else if (m == "manual") {
      manualMode = true;
      oledDirty = true;
    }
  }
  if (server.hasArg("r1")) {
    manualMode = true; // Pressing Button R1 automatically switches to Manual Mode
    String v = server.arg("r1");
    r1State = (v == "toggle") ? !r1State : (v == "1" || v == "true");
  }
  if (server.hasArg("r2")) {
    manualMode = true; // Pressing Button R2 automatically switches to Manual Mode
    String v = server.arg("r2");
    r2State = (v == "toggle") ? !r2State : (v == "1" || v == "true");
  }
  if (server.hasArg("tempThresh")) {
    tempThreshold = constrain(server.arg("tempThresh").toFloat(), 0.0f, 80.0f);
    tempUpd = true;
  }
  if (server.hasArg("ldrThreshRaw")) {
    ldrThreshold = constrain(server.arg("ldrThreshRaw").toInt(), 0, 4095);
    ldrUpd = true;
  } else if (server.hasArg("lightThresh")) {
    ldrThreshold = map(constrain(server.arg("lightThresh").toInt(), 0, 100), 0, 100, 0, 4095);
    ldrUpd = true;
  }
  if (ldrUpd || tempUpd) {
    applyNewThresholds(ldrUpd, tempUpd);
  } else {
    updateRelays();
    syncBlynkRelays();
    oledDirty = true;
  }
  sendStatusJson();
}

void handleApiSerial() {
  String cmd = server.arg("cmd");
  Serial.println("> " + cmd);
  lastSerialMsg = processSerialCommand(cmd);
  serialMsgSeq++;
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
  server.on("/api/serial", HTTP_GET, handleApiSerial);
  server.on("/api/serial", HTTP_OPTIONS, []() { sendCors(); server.send(204); });
  server.begin();

  Serial.printf("Offline AP IP: %s\n", WiFi.softAPIP().toString().c_str());
  Serial.println("[Serial] Ready! Set thresholds anytime: LDR <0-4095> | TEMP <C> (e.g. LDR 2500 or TEMP 26.5)");
}

void loop() {
  unsigned long now = millis();
  server.handleClient();
  handleSerialInput();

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

  // Button 1 (Pin 16): Falling-edge debounced toggle -> switches to Manual Mode & latches ON/OFF
  bool raw1 = digitalRead(PIN_BTN_1);
  if (raw1 != btn1LastRaw) {
    btn1LastRaw = raw1;
    btn1DebMs = now;
  }
  if ((now - btn1DebMs) > 45 && raw1 != btn1Stable) {
    btn1Stable = raw1;
    if (btn1Stable == LOW) { // Trigger once per physical press; never oscillates while held!
      btn1Count++;
      manualMode = true;
      r1State = !r1State;
      updateRelays();
      syncBlynkRelays();
      oledDirty = true;
    }
  }

  // Button 2 (Pin 17): Falling-edge debounced toggle -> switches to Manual Mode & latches ON/OFF
  bool raw2 = digitalRead(PIN_BTN_2);
  if (raw2 != btn2LastRaw) {
    btn2LastRaw = raw2;
    btn2DebMs = now;
  }
  if ((now - btn2DebMs) > 45 && raw2 != btn2Stable) {
    btn2Stable = raw2;
    if (btn2Stable == LOW) { // Trigger once per physical press; never oscillates while held!
      btn2Count++;
      manualMode = true;
      r2State = !r2State;
      updateRelays();
      syncBlynkRelays();
      oledDirty = true;
    }
  }

  // Read & display sensor data every 1 second (1000 ms)
  static unsigned long lastReadMs = 0;
  if (now - lastReadMs >= 1000) {
    lastReadMs = now;

    int ldr = analogRead(PIN_LDR);
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    lastLdr = ldr;
    lastTemp = temp;
    lastHum = hum;
    oledDirty = true;

    // In Auto Mode, relays turn ON and OFF continuously based on sensors
    if (!manualMode) {
      if (applyAutoSensors()) {
        syncBlynkRelays();
      }
    } else {
      updateRelays();
    }

    Serial.printf("MODE:%s | LDR:%d | T:%.1fC | H:%.0f%% | R1:%s | R2:%s\n",
                  manualMode ? "MANUAL" : "AUTO",
                  ldr, temp, hum,
                  r1State ? "ON" : "OFF",
                  r2State ? "ON" : "OFF");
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
