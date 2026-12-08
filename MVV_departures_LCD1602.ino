#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WiFiMulti.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#include <ArduinoJson.h>
#include <LiquidCrystal.h>
#include <time.h>

#define STASSID "XXX"
#define STAPSK  "XXX"

// ---- Timing ----
const unsigned long FETCH_INTERVAL  = 30000;  // refresh data
const unsigned long SWITCH_INTERVAL = 5000;  // alternate stations

// ---- MVG API (unofficial!) ----
#define API_HOST "www.mvg.de"
#define API_URL  "https://www.mvg.de/api/bgw-pt/v3/departures"

struct Station {
  const char* globalId;
  const char* label;                 // text shown for the direction
  const char* keywords[4];           // destination keywords (nullptr-terminated)
  bool        keywordsAreWhitelist;  // true: dest must match, false: dest must NOT match
  String      dep[2][2];             // [row][0]=line, [row][1]=minutes
  int         count;
};

// ---------------------------------------------------------------------
// Station table. Each line is one Station:
// { globalId, label, { keywords... }, whitelist? }
//
// globalId: ID of the stop. Get it from
//   https://www.mvg.de/api/bgw-pt/v3/locations?query=<StationName>
// label:    text shown on the LCD for this direction (max. ~9 characters)
// keywords: final destinations of the trains, as the API spells them
//           (end the list with nullptr if you use fewer than 4)
// whitelist: true  = show ONLY trains going to these destinations
//            false = HIDE trains going to these destinations
// ---------------------------------------------------------------------
Station stations[2] = {
  // Station A: hide trains heading in the wrong direction (blacklist)
  { "de:09162:XXXX", "DirectionA", {"Destination1", "Destination2", nullptr, nullptr}, false },
  // Station B: show only trains to specific destinations (whitelist)
  { "de:09162:YYYY", "DirectionB", {"Destination3", "Destination4", nullptr, nullptr}, true  },
};

// ---- LCD (D1 mini) ----
const int rs = D7, en = D6, d4 = D4, d5 = D3, d6 = D1, d7 = D2;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

ESP8266WiFiMulti WiFiMulti;
unsigned long lastFetch = 0, lastSwitch = 0;
int shown = 0;
bool haveData = false;

bool destinationMatches(const Station& s, const String& dest) {
  bool hit = false;
  for (int i = 0; i < 4 && s.keywords[i]; i++) {
    if (dest.indexOf(s.keywords[i]) >= 0) { hit = true; break; }
  }
  return s.keywordsAreWhitelist ? hit : !hit;
}

// Returns HTTP code (or negative on own errors: -1 JSON error, -2 begin failed)
int fetchStation(Station& s) {
  Serial.printf("Free heap before TLS: %u\n", ESP.getFreeHeap());

  std::unique_ptr<BearSSL::WiFiClientSecure> client(new BearSSL::WiFiClientSecure);
  client->setInsecure();

  // Only shrink buffers if the server supports it, otherwise use a larger RX buffer
  if (client->probeMaxFragmentLength(API_HOST, 443, 1024)) {
    Serial.println("MFLN supported: small buffers");
    client->setBufferSizes(1024, 1024);
  } else {
    Serial.println("MFLN not supported: larger RX buffer");
    client->setBufferSizes(4096, 512);
  }

  HTTPClient https;
  https.useHTTP10(true);   // no chunked encoding -> stream parsing works
  String url = String(API_URL) + "?globalId=" + s.globalId +
               "&limit=15&transportTypes=SBAHN";
  if (!https.begin(*client, url)) return -2;

  https.addHeader("User-Agent", "Mozilla/5.0 (ESP8266)");
  https.addHeader("Accept", "application/json");

  int code = https.GET();
  Serial.printf("[%s] HTTP code: %d (%s)\n", s.label, code,
                code < 0 ? https.errorToString(code).c_str() : "ok");

  if (code == HTTP_CODE_OK) {
    // Only keep the fields we need -> small RAM footprint
    StaticJsonDocument<256> filter;
    JsonObject f = filter.createNestedObject();
    f["label"] = true;
    f["destination"] = true;
    f["realtimeDepartureTime"] = true;
    f["cancelled"] = true;

    DynamicJsonDocument doc(4096);
    DeserializationError err = deserializeJson(doc, https.getStream(),
                                               DeserializationOption::Filter(filter));
    if (err) {
      Serial.print("JSON error: ");
      Serial.println(err.c_str());
      https.end();
      return -1;
    }

    time_t now = time(nullptr);
    s.count = 0;
    for (JsonObject d : doc.as<JsonArray>()) {
      if (s.count >= 2) break;
      if (d["cancelled"] | false) continue;
      String dest = d["destination"].as<String>();
      if (!destinationMatches(s, dest)) continue;

      // ASSUMPTION: epoch milliseconds. Verify with curl.
      long long rtMs = d["realtimeDepartureTime"].as<long long>();
      long mins = (long)((rtMs / 1000 - now) / 60);
      if (mins < 0) mins = 0;

      s.dep[s.count][0] = d["label"].as<String>();
      s.dep[s.count][1] = String(mins);
      s.count++;
    }
  }
  https.end();
  return code;
}

void showStation(const Station& s) {
  lcd.clear();
  if (s.count == 0) {
    lcd.print("Keine Abfahrt");
    lcd.setCursor(0, 1);
    lcd.print(s.label);
    return;
  }
  for (int row = 0; row < s.count && row < 2; row++) {
    lcd.setCursor(0, row);
    lcd.print(s.dep[row][0]);              // line, e.g. S4
    lcd.setCursor(3, row);
    lcd.print(s.label);                    // direction label
    String m = s.dep[row][1];
    lcd.setCursor(16 - m.length(), row);   // minutes, right-aligned
    lcd.print(m);
  }
}

void showError(int code) {
  lcd.clear();
  lcd.print("HTTP-GET failed");
  lcd.setCursor(0, 1);
  lcd.print("Error: " + String(code));
}

void setup() {
  Serial.begin(115200);
  lcd.begin(16, 2);

  WiFi.hostname("D1-mini-sbahn");
  WiFi.mode(WIFI_STA);
  WiFiMulti.addAP(STASSID, STAPSK);

  while (WiFiMulti.run() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting...");
    lcd.clear();
    lcd.print("Connecting...");
  }

  // NTP, needed to turn timestamps into "minutes from now"
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  lcd.clear();
  lcd.print("Syncing time...");
  while (time(nullptr) < 1700000000) delay(200);

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  lcd.clear();
  lcd.print("Connected! IP:");
  lcd.setCursor(0, 1);
  lcd.print(WiFi.localIP());
  delay(3000);
}

void loop() {
  unsigned long ms = millis();

  if (WiFi.status() != WL_CONNECTED) {
    lcd.clear();
    lcd.print("No WiFi!");
    lcd.setCursor(0, 1);
    lcd.print("Reconnecting...");
    WiFiMulti.run();
    delay(2000);
    return;
  }

  if (!haveData || ms - lastFetch >= FETCH_INTERVAL) {
    lastFetch = ms;
    int err = 0;
    for (int i = 0; i < 2; i++) {
      int c = fetchStation(stations[i]);
      if (c != HTTP_CODE_OK) err = c;
    }
    if (err != 0) {
      showError(err);
      haveData = false;          // retry on the next loop pass after the interval
    } else {
      haveData = true;
      showStation(stations[shown]);
    }
  }

  if (haveData && ms - lastSwitch >= SWITCH_INTERVAL) {
    lastSwitch = ms;
    shown = (shown + 1) % 2;
    showStation(stations[shown]);
  }
  delay(50);
}
