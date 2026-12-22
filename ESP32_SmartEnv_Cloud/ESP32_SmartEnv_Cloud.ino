#include <Wire.h>
#include <WiFi.h>
#include <WiFiManager.h>        // Install "WiFiManager" by tzapu (works on ANY Wi-Fi via captive portal)
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <time.h>
#include <U8g2lib.h>
#include <DHT.h>
#include "web_ui.h"

// ============================================================================
// PIN DEFINITIONS & THRESHOLDS
// ============================================================================
#define PIN_LDR         36      // Analog input (VP)
#define PIN_DHT         32      // Moved from 34 -> 32 (GPIO 34 is input-only; DHT22 needs bidirectional pin!)
#define PIN_RELAY_1     13      // Relay IN1
#define PIN_RELAY_2     12      // Relay IN2
#define PIN_BTN_1       16      // Button 1 -> GND (Diagonal pins on 4-pin tactile switch)
#define PIN_BTN_2       17      // Button 2 -> GND (Diagonal pins on 4-pin tactile switch)

#define RELAY_ON        LOW     // Most relay modules are Active-LOW
#define RELAY_OFF       HIGH

#define LDR_THRESHOLD   2000    // Above = R1 ON, Below = R1 OFF
#define TEMP_THRESHOLD  25.0f   // Above = R2 ON, Below = R2 OFF

// Telegram Bot Token
#define BOT_TOKEN       "9064443002:AAH2IdvaUYz59t6DOfA_ZSDQ_7TOfca_Ea4"
#define TG_API_BASE     "https://api.telegram.org/bot" BOT_TOKEN

// ============================================================================
// HARDWARE, SERVER & STORAGE STATE
// ============================================================================
DHT dht(PIN_DHT, DHT22);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
WebServer httpServer(80);

float curTemp = 0.0f, curHum = 0.0f;
int   curLdr  = 0;
bool  dhtValid = false;

bool r1State = false, r2State = false;
bool lastLdrHigh = false, lastTempHigh = false;
bool firstLdrRead = true, firstTempRead = true;

// Hardware-interrupt button flags + safe loop debounce
volatile bool btn1Flag = false, btn2Flag = false;
unsigned long lastBtn1Ms = 0, lastBtn2Ms = 0;
int lastBtn1Level = HIGH, lastBtn2Level = HIGH;

void IRAM_ATTR onBtn1Isr() { btn1Flag = true; }
void IRAM_ATTR onBtn2Isr() { btn2Flag = true; }

// Recent RAM ring buffer for live graphs (Dashboard & Telegram QuickChart)
struct Sample {
  unsigned long epoch;
  float temp;
  float hum;
  int   ldr;
  bool  r1;
  bool  r2;
};
static const int HIST_MAX = 24;
Sample hist[HIST_MAX];
int histCount = 0;

// Telegram polling & live-graph session state
long lastUpdateId = 0;
String liveChatId = "";
long   liveMsgId  = 0;
unsigned long liveUntilMs    = 0;
unsigned long lastLiveEditMs = 0;
unsigned long lastTgPollMs   = 0;
unsigned long lastLogSaveMs  = 0;

// ============================================================================
// HARDWARE HELPERS (RELAYS & OLED)
// ============================================================================
void updateRelays() {
  digitalWrite(PIN_RELAY_1, r1State ? RELAY_ON : RELAY_OFF);
  digitalWrite(PIN_RELAY_2, r2State ? RELAY_ON : RELAY_OFF);
}

void drawOled() {
  u8g2.clearBuffer();
  u8g2.setFontPosTop();
  u8g2.setFont(u8g2_font_6x10_tf);

  u8g2.drawUTF8(2, 1, "ESP32 Monitor");
  if (WiFi.status() == WL_CONNECTED) {
    String ip = WiFi.localIP().toString();
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawUTF8(127 - ip.length() * 5, 2, ip.c_str());
  }
  u8g2.drawLine(0, 11, 127, 11);

  u8g2.setFont(u8g2_font_6x10_tf);
  char buf[32];
  if (!dhtValid) {
    u8g2.drawUTF8(2, 15, "DHT22: Error");
  } else {
    snprintf(buf, sizeof(buf), "T:%.1fC  H:%.0f%%", curTemp, curHum);
    u8g2.drawUTF8(2, 15, buf);
  }

  snprintf(buf, sizeof(buf), "LDR: %d (%s)", curLdr, (curLdr > LDR_THRESHOLD) ? "HIGH" : "LOW");
  u8g2.drawUTF8(2, 28, buf);

  snprintf(buf, sizeof(buf), "R1:%s", r1State ? "ON " : "OFF");
  u8g2.drawUTF8(2, 46, buf);
  snprintf(buf, sizeof(buf), "R2:%s", r2State ? "ON " : "OFF");
  u8g2.drawUTF8(68, 46, buf);

  u8g2.sendBuffer();
}

// ============================================================================
// LITTLEFS DATA LOGGER (STORES HISTORY FOR 1H / 1D / 1W / 1M DOWNLOADS)
// ============================================================================
unsigned long getNowEpoch() {
  time_t now;
  time(&now);
  return (now > 1700000000) ? (unsigned long)now : (millis() / 1000UL);
}

void appendLogToFlash(unsigned long epoch) {
  // Keep file under ~1.2 MB to avoid filling LittleFS
  if (LittleFS.exists("/logs.csv")) {
    File fCheck = LittleFS.open("/logs.csv", "r");
    if (fCheck && fCheck.size() > 1200000) {
      fCheck.close();
      LittleFS.remove("/logs.csv");
    } else if (fCheck) {
      fCheck.close();
    }
  }

  bool needHeader = !LittleFS.exists("/logs.csv");
  File f = LittleFS.open("/logs.csv", "a");
  if (!f) return;
  if (needHeader) {
    f.println("Epoch,DateTime,Temperature_C,Humidity_Pct,LDR,Relay1,Relay2");
  }
  char dtBuf[24] = "Uptime";
  if (epoch > 1700000000) {
    time_t t = (time_t)epoch;
    struct tm* tmInfo = localtime(&t);
    strftime(dtBuf, sizeof(dtBuf), "%Y-%m-%d %H:%M:%S", tmInfo);
  }
  f.printf("%lu,%s,%.1f,%.1f,%d,%s,%s\n",
           epoch, dtBuf,
           dhtValid ? curTemp : 0.0f,
           dhtValid ? curHum  : 0.0f,
           curLdr,
           r1State ? "ON" : "OFF",
           r2State ? "ON" : "OFF");
  f.close();
}

String buildFilteredCsv(unsigned long secondsBack) {
  String out = "Epoch,DateTime,Temperature_C,Humidity_Pct,LDR,Relay1,Relay2\n";
  File f = LittleFS.open("/logs.csv", "r");
  if (!f) return out;

  unsigned long nowEp = getNowEpoch();
  unsigned long cutoff = (nowEp > secondsBack) ? (nowEp - secondsBack) : 0;

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0 || line.startsWith("Epoch")) continue;
    int commaIdx = line.indexOf(',');
    if (commaIdx > 0) {
      unsigned long rowEp = (unsigned long)line.substring(0, commaIdx).toInt();
      if (rowEp >= cutoff) {
        out += line + "\n";
      }
    }
  }
  f.close();
  return out;
}

// ============================================================================
// URL ENCODING & TELEGRAM HTTPS HELPERS (NO EXTERNAL BOT LIBRARY REQUIRED)
// ============================================================================
String urlEncode(const String& str) {
  String encoded = "";
  const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < str.length(); i++) {
    char c = str[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else {
      encoded += '%';
      encoded += hex[(c >> 4) & 0x0F];
      encoded += hex[c & 0x0F];
    }
  }
  return encoded;
}

String tgPostJson(const String& method, const String& jsonBody) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);
  String resp = "";
  if (http.begin(client, String(TG_API_BASE) + "/" + method)) {
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(jsonBody);
    if (code > 0) resp = http.getString();
    http.end();
  }
  return resp;
}

String buildQuickChartUrl() {
  String labels = "", tData = "", lData = "";
  int start = max(0, histCount - 12);
  for (int i = start; i < histCount; i++) {
    if (i > start) { labels += ","; tData += ","; lData += ","; }
    labels += "'" + String(i - start + 1) + "'";
    tData  += String(hist[i].temp, 1);
    lData  += String((hist[i].ldr * 100) / 4095); // Scale LDR 0-100% on chart
  }
  if (histCount == 0) {
    labels = "'1'"; tData = String(curTemp, 1); lData = String((curLdr * 100) / 4095);
  }
  String chartCfg = "{type:'line',data:{labels:[" + labels + "],datasets:["
                    "{label:'Temp(C)',data:[" + tData + "],borderColor:'rgb(244,63,94)',fill:false},"
                    "{label:'LDR(%)',data:[" + lData + "],borderColor:'rgb(245,158,11)',fill:false}"
                    "]}}";
  return "https://quickchart.io/chart?w=600&h=300&bkg=white&c=" + urlEncode(chartCfg);
}

String buildLiveCaption() {
  String cap = "📡 *ESP32 Live Telemetry*\n";
  cap += "🌡 Temp: *" + (dhtValid ? String(curTemp, 1) + " °C" : String("Error")) + "*\n";
  cap += "💧 Humidity: *" + (dhtValid ? String(curHum, 0) + " %" : String("Error")) + "*\n";
  cap += "☀️ LDR: *" + String(curLdr) + "* (" + String(curLdr > LDR_THRESHOLD ? "HIGH" : "LOW") + ")\n";
  cap += "💡 Relay 1: *" + String(r1State ? "ON" : "OFF") + "*  |  ";
  cap += "🌀 Relay 2: *" + String(r2State ? "ON" : "OFF") + "*\n";
  cap += "🌐 IP: `" + WiFi.localIP().toString() + "`";
  return cap;
}

void sendLiveGraph(const String& chatId) {
  String chartUrl = buildQuickChartUrl();
  String caption  = buildLiveCaption();
  caption.replace("\n", "\\n");
  caption.replace("\"", "\\\"");

  String body = "{\"chat_id\":\"" + chatId + "\","
                "\"photo\":\"" + chartUrl + "\","
                "\"caption\":\"" + caption + "\","
                "\"parse_mode\":\"Markdown\","
                "\"reply_markup\":{\"inline_keyboard\":[[{\"text\":\"🔄 Live 60s\",\"callback_data\":\"live_start\"},{\"text\":\"⏹ Stop\",\"callback_data\":\"live_stop\"}]]}}";

  String resp = tgPostJson("sendPhoto", body);
  // Extract message_id so we can update the graph in-place!
  int idx = resp.indexOf("\"message_id\":");
  if (idx > 0) {
    liveChatId   = chatId;
    liveMsgId    = resp.substring(idx + 13).toInt();
    liveUntilMs  = millis() + 60000UL; // Auto-update live for 60 seconds
    lastLiveEditMs = millis();
  }
}

void updateLiveGraphInPlace() {
  if (liveChatId.length() == 0 || liveMsgId == 0 || millis() > liveUntilMs) return;
  if (millis() - lastLiveEditMs < 5000UL) return; // Update Telegram graph every 5s
  lastLiveEditMs = millis();

  String chartUrl = buildQuickChartUrl();
  String caption  = buildLiveCaption() + "\n⏱ _Live updating..._";
  caption.replace("\n", "\\n");
  caption.replace("\"", "\\\"");

  String body = "{\"chat_id\":\"" + liveChatId + "\","
                "\"message_id\":" + String(liveMsgId) + ","
                "\"media\":{\"type\":\"photo\",\"media\":\"" + chartUrl + "\","
                "\"caption\":\"" + caption + "\",\"parse_mode\":\"Markdown\"},"
                "\"reply_markup\":{\"inline_keyboard\":[[{\"text\":\"🔄 Extend Live\",\"callback_data\":\"live_start\"},{\"text\":\"⏹ Stop\",\"callback_data\":\"live_stop\"}]]}}";
  tgPostJson("editMessageMedia", body);
}

void sendCsvDocument(const String& chatId, const String& filename, const String& csvContent) {
  WiFiClientSecure client;
  client.setInsecure();
  if (!client.connect("api.telegram.org", 443)) return;

  String boundary = "----ESP32Boundary7MA4YWxkTrZu0gW";
  String head = "--" + boundary + "\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + chatId + "\r\n"
                "--" + boundary + "\r\nContent-Disposition: form-data; name=\"document\"; filename=\"" + filename + "\"\r\n"
                "Content-Type: text/csv\r\n\r\n";
  String tail = "\r\n--" + boundary + "--\r\n";
  size_t totalLen = head.length() + csvContent.length() + tail.length();

  client.println("POST /bot" BOT_TOKEN "/sendDocument HTTP/1.1");
  client.println("Host: api.telegram.org");
  client.println("Content-Type: multipart/form-data; boundary=" + boundary);
  client.println("Content-Length: " + String(totalLen));
  client.println();
  client.print(head);
  client.print(csvContent);
  client.print(tail);

  unsigned long t = millis();
  while (client.connected() && millis() - t < 5000) {
    if (client.available()) { client.readString(); break; }
    delay(10);
  }
  client.stop();
}

void sendTextReply(const String& chatId, const String& text, const String& replyMarkup = "") {
  String t = text;
  t.replace("\n", "\\n");
  t.replace("\"", "\\\"");
  String body = "{\"chat_id\":\"" + chatId + "\",\"text\":\"" + t + "\",\"parse_mode\":\"Markdown\"";
  if (replyMarkup.length() > 0) body += ",\"reply_markup\":" + replyMarkup;
  body += "}";
  tgPostJson("sendMessage", body);
}

void handleTelegramCommand(const String& chatId, String text) {
  text.trim();
  String low = text;
  low.toLowerCase();

  if (low == "/start" || low == "/help") {
    sendTextReply(chatId,
      "🤖 *ESP32 Smart Monitor Bot*\n"
      "• `/live` — Live sensor data & real-time graph\n"
      "• `/view` — Open the live `index.html` web dashboard\n"
      "• `/Relay 1` — Toggle Relay 1 ON/OFF\n"
      "• `/Relay 2` — Toggle Relay 2 ON/OFF\n"
      "• `/download` — Download data in Sheets (CSV) format");
  } else if (low == "/live") {
    sendLiveGraph(chatId);
  } else if (low == "/view") {
    String url = "http://" + WiFi.localIP().toString() + "/";
    sendTextReply(chatId,
      "🌐 *Live Web Dashboard (`index.html` hosted on ESP32)*\n"
      "Open on the same Wi-Fi:\n" + url + "\n\n"
      "_Or use `/live` anytime to view the live graph inside Telegram from anywhere._");
  } else if (low == "/relay 1" || low == "/relay1" || low == "/relay_1" || low == "/r1") {
    r1State = !r1State;
    updateRelays();
    drawOled();
    sendTextReply(chatId, "💡 *Relay 1* is now *" + String(r1State ? "ON" : "OFF") + "*");
  } else if (low == "/relay 2" || low == "/relay2" || low == "/relay_2" || low == "/r2") {
    r2State = !r2State;
    updateRelays();
    drawOled();
    sendTextReply(chatId, "🌀 *Relay 2* is now *" + String(r2State ? "ON" : "OFF") + "*");
  } else if (low == "/download") {
    String kb = "{\"inline_keyboard\":["
                "[{\"text\":\"⏱ Past 1 Hour\",\"callback_data\":\"dl_1h\"},{\"text\":\"📅 Past 1 Day\",\"callback_data\":\"dl_1d\"}],"
                "[{\"text\":\"🗓 Past 1 Week\",\"callback_data\":\"dl_1w\"},{\"text\":\"📆 Past 1 Month\",\"callback_data\":\"dl_1m\"}]"
                "]}";
    sendTextReply(chatId, "📊 *Select the time range you want to download (Sheets CSV):*", kb);
  }
}

void handleTelegramCallback(const String& cbId, const String& chatId, const String& data) {
  tgPostJson("answerCallbackQuery", "{\"callback_query_id\":\"" + cbId + "\"}");

  if (data == "live_start") {
    liveChatId = chatId;
    liveUntilMs = millis() + 60000UL;
    updateLiveGraphInPlace();
  } else if (data == "live_stop") {
    liveUntilMs = 0;
    sendTextReply(chatId, "⏹ Live graph updates stopped.");
  } else if (data.startsWith("dl_")) {
    unsigned long sec = 3600UL;
    String label = "1_hour";
    if (data == "dl_1d") { sec = 86400UL;   label = "1_day"; }
    if (data == "dl_1w") { sec = 604800UL;  label = "1_week"; }
    if (data == "dl_1m") { sec = 2592000UL; label = "1_month"; }
    sendTextReply(chatId, "⏳ Preparing `" + label + "` Sheets CSV file...");
    String csv = buildFilteredCsv(sec);
    sendCsvDocument(chatId, "esp32_data_" + label + ".csv", csv);
  }
}

// Extract JSON string field helper
String extractJsonStr(const String& src, const String& key, int fromPos) {
  String pat = "\"" + key + "\":\"";
  int p = src.indexOf(pat, fromPos);
  if (p < 0) return "";
  p += pat.length();
  int end = src.indexOf("\"", p);
  return (end > p) ? src.substring(p, end) : "";
}

void pollTelegram() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (millis() - lastTgPollMs < 2000UL) return;
  lastTgPollMs = millis();

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(5000);
  String url = String(TG_API_BASE) + "/getUpdates?timeout=0&limit=5&offset=" + String(lastUpdateId + 1);
  if (!http.begin(client, url)) return;

  int code = http.GET();
  if (code == 200) {
    String body = http.getString();
    int pos = 0;
    while (true) {
      int uIdx = body.indexOf("\"update_id\":", pos);
      if (uIdx < 0) break;
      long uid = body.substring(uIdx + 12).toInt();
      if (uid > lastUpdateId) lastUpdateId = uid;

      int nextIdx = body.indexOf("\"update_id\":", uIdx + 12);
      String chunk = (nextIdx > 0) ? body.substring(uIdx, nextIdx) : body.substring(uIdx);

      if (chunk.indexOf("\"callback_query\"") >= 0) {
        String cbId = extractJsonStr(chunk, "id", 0);
        int chatKey = chunk.indexOf("\"chat\":{\"id\":");
        String chatId = (chatKey >= 0) ? String(chunk.substring(chatKey + 13).toInt()) : "";
        String data = extractJsonStr(chunk, "data", 0);
        if (chatId.length() > 0 && data.length() > 0) handleTelegramCallback(cbId, chatId, data);
      } else if (chunk.indexOf("\"text\":\"") >= 0) {
        int chatKey = chunk.indexOf("\"chat\":{\"id\":");
        String chatId = (chatKey >= 0) ? String(chunk.substring(chatKey + 13).toInt()) : "";
        String txt = extractJsonStr(chunk, "text", 0);
        if (chatId.length() > 0 && txt.length() > 0) handleTelegramCommand(chatId, txt);
      }
      pos = uIdx + 12;
    }
  }
  http.end();
}

// ============================================================================
// LOCAL WEB SERVER FOR index.html LIVE DASHBOARD (PORT 80)
// ============================================================================
void sendCors() {
  httpServer.sendHeader("Access-Control-Allow-Origin", "*");
  httpServer.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  httpServer.sendHeader("Access-Control-Allow-Private-Network", "true");
  httpServer.sendHeader("Cache-Control", "no-store");
}

void setupWebServer() {
  // Serve embedded index.html directly from ESP32 PROGMEM flash
  httpServer.on("/", HTTP_GET, []() {
    sendCors();
    httpServer.send_P(200, "text/html", INDEX_HTML);
  });

  httpServer.on("/api/status", HTTP_GET, []() {
    sendCors();
    String json = "{";
    json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
    json += "\"temp\":" + String(dhtValid ? curTemp : 0.0f, 1) + ",";
    json += "\"hum\":" + String(dhtValid ? curHum : 0.0f, 1) + ",";
    json += "\"dhtValid\":" + String(dhtValid ? "true" : "false") + ",";
    json += "\"ldr\":" + String(curLdr) + ",";
    json += "\"r1\":" + String(r1State ? "true" : "false") + ",";
    json += "\"r2\":" + String(r2State ? "true" : "false") + ",";
    json += "\"uptime\":" + String(millis() / 1000UL);
    json += "}";
    httpServer.send(200, "application/json", json);
  });

  httpServer.on("/api/control", HTTP_GET, []() {
    sendCors();
    if (httpServer.hasArg("r1")) {
      String v = httpServer.arg("r1");
      r1State = (v == "toggle") ? !r1State : (v == "1" || v == "true");
    }
    if (httpServer.hasArg("r2")) {
      String v = httpServer.arg("r2");
      r2State = (v == "toggle") ? !r2State : (v == "1" || v == "true");
    }
    updateRelays();
    drawOled();
    httpServer.send(200, "application/json", "{\"ok\":true}");
  });

  httpServer.on("/api/download", HTTP_GET, []() {
    sendCors();
    String r = httpServer.hasArg("range") ? httpServer.arg("range") : "1h";
    unsigned long sec = 3600UL;
    if (r == "1d") sec = 86400UL;
    else if (r == "1w") sec = 604800UL;
    else if (r == "1m") sec = 2592000UL;
    httpServer.sendHeader("Content-Disposition", "attachment; filename=\"esp32_data_" + r + ".csv\"");
    httpServer.send(200, "text/csv", buildFilteredCsv(sec));
  });

  httpServer.onNotFound([]() {
    sendCors();
    httpServer.send(httpServer.method() == HTTP_OPTIONS ? 204 : 404);
  });
  httpServer.begin();
}

// ============================================================================
// SETUP & MAIN LOOP
// ============================================================================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_RELAY_1, OUTPUT);
  pinMode(PIN_RELAY_2, OUTPUT);
  updateRelays();

  pinMode(PIN_BTN_1, INPUT_PULLUP);
  pinMode(PIN_BTN_2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_1), onBtn1Isr, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_2), onBtn2Isr, FALLING);

  Wire.begin(21, 22);
  u8g2.begin();
  pinMode(PIN_DHT, INPUT_PULLUP);
  dht.begin();
  LittleFS.begin(true);

  u8g2.clearBuffer();
  u8g2.setFontPosTop();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawUTF8(2, 16, "WiFi Setup Portal:");
  u8g2.drawUTF8(2, 30, "AP: ESP32-Monitor");
  u8g2.sendBuffer();

  // Works on ANY Wi-Fi: connects to saved Wi-Fi or opens "ESP32-Monitor" captive portal
  WiFiManager wm;
  wm.setConfigPortalTimeout(180);
  wm.autoConnect("ESP32-Monitor");

  if (WiFi.status() == WL_CONNECTED) {
    configTime(8 * 3600, 0, "pool.ntp.org", "time.nist.gov"); // Sync UTC+8 time for 1h/1d/1w/1m logs
    setupWebServer();
    Serial.print("Connected! IP: ");
    Serial.println(WiFi.localIP());
  }
}

void loop() {
  unsigned long now = millis();
  httpServer.handleClient();

  // Physical Button 1 (Pin 16 -> GND) -> Toggle Relay 1 anytime
  int b1Now = digitalRead(PIN_BTN_1);
  if (btn1Flag || (b1Now == LOW && lastBtn1Level == HIGH)) {
    btn1Flag = false;
    if (now - lastBtn1Ms > 250) {
      lastBtn1Ms = now;
      r1State = !r1State;
      updateRelays();
      drawOled();
      Serial.printf("[BTN1] Pin 16 pressed -> R1: %s\n", r1State ? "ON" : "OFF");
    }
  }
  lastBtn1Level = b1Now;

  // Physical Button 2 (Pin 17 -> GND) -> Toggle Relay 2 anytime
  int b2Now = digitalRead(PIN_BTN_2);
  if (btn2Flag || (b2Now == LOW && lastBtn2Level == HIGH)) {
    btn2Flag = false;
    if (now - lastBtn2Ms > 250) {
      lastBtn2Ms = now;
      r2State = !r2State;
      updateRelays();
      drawOled();
      Serial.printf("[BTN2] Pin 17 pressed -> R2: %s\n", r2State ? "ON" : "OFF");
    }
  }
  lastBtn2Level = b2Now;

  // Read Sensors & Auto-control on threshold crossing every 1 second
  static unsigned long lastReadMs = 0;
  if (now - lastReadMs >= 1000) {
    lastReadMs = now;

    curLdr = analogRead(PIN_LDR);
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    dhtValid = (!isnan(t) && !isnan(h));
    if (dhtValid) { curTemp = t; curHum = h; }

    bool ldrHigh = (curLdr > LDR_THRESHOLD);
    if (firstLdrRead || ldrHigh != lastLdrHigh) {
      lastLdrHigh = ldrHigh;
      r1State = ldrHigh;
      firstLdrRead = false;
    }

    if (dhtValid) {
      bool tempHigh = (curTemp > TEMP_THRESHOLD);
      if (firstTempRead || tempHigh != lastTempHigh) {
        lastTempHigh = tempHigh;
        r2State = tempHigh;
        firstTempRead = false;
      }
    }

    updateRelays();
    drawOled();

    Serial.printf("LDR:%d | T:%.1fC | Btn1(16):%d | Btn2(17):%d | R1:%s | R2:%s\n",
                  curLdr, curTemp, digitalRead(PIN_BTN_1), digitalRead(PIN_BTN_2),
                  r1State ? "ON" : "OFF", r2State ? "ON" : "OFF");

    // Record to RAM history & LittleFS flash log every 10 seconds
    if (now - lastLogSaveMs >= 10000UL || histCount == 0) {
      lastLogSaveMs = now;
      unsigned long ep = getNowEpoch();
      if (histCount < HIST_MAX) {
        hist[histCount++] = { ep, curTemp, curHum, curLdr, r1State, r2State };
      } else {
        for (int i = 1; i < HIST_MAX; i++) hist[i - 1] = hist[i];
        hist[HIST_MAX - 1] = { ep, curTemp, curHum, curLdr, r1State, r2State };
      }
      appendLogToFlash(ep);
    }
  }

  // Service Telegram Bot commands & live graph updates
  pollTelegram();
  updateLiveGraphInPlace();
}
