/*
  IoT WiFi Car Tracker - ESP32 + NEO-6M GPS -> Firebase Realtime Database
  Sends one position every 15 seconds:
    PUT  /car/live.json      latest position (overwritten)
    POST /car/history.json   one new entry per update (route history)

  Wiring:  GPS VCC -> 3V3 | GPS GND -> GND | GPS TX -> GPIO16 (RX2) | GPS RX -> GPIO17 (TX2)
  Library: TinyGPSPlus by Mikal Hart (Library Manager)
  Board:   ESP32 Dev Module, upload speed 115200
*/
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <TinyGPS++.h>

TinyGPSPlus gps;
HardwareSerial gpsSerial(2);

// ====== CHANGE THESE 3 LINES ======
const char* ssid = "YOUR_WIFI";
const char* pass = "YOUR_PASS";
const String BASE = "https://YOUR-PROJECT-default-rtdb.firebaseio.com";  // no "/" at the end
// ==================================

const unsigned long SEND_INTERVAL = 15000;   // milliseconds between entries

unsigned long lastSend = 0;
unsigned long lastStatus = 0;

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 40) {   // waits up to 20 s
    delay(500);
    Serial.print(".");
    tries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi FAILED, will retry");
  }
}

void send(String method, String path, String json) {
  WiFiClientSecure client;
  client.setInsecure();      // skips certificate checking: fine for a demo, add certificate pinning for real use
  HTTPClient http;
  http.begin(client, BASE + path);
  http.addHeader("Content-Type", "application/json");
  int code = (method == "PUT") ? http.PUT(json) : http.POST(json);
  Serial.printf("%s %s -> HTTP %d\n", method.c_str(), path.c_str(), code);
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting...");
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);   // GPS TX -> GPIO16, GPS RX -> GPIO17
  WiFi.setAutoReconnect(true);
  connectWiFi();
}

void loop() {
  // 1. Read GPS data continuously
  while (gpsSerial.available()) gps.encode(gpsSerial.read());

  // 2. Reconnect WiFi if it dropped
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    return;
  }

  // 3. Every 15 s: send the location if the GPS has a fix
  if (millis() - lastSend >= SEND_INTERVAL && gps.location.isValid()) {
    lastSend = millis();
    String json = "{\"lat\":" + String(gps.location.lat(), 6) +
                  ",\"lon\":" + String(gps.location.lng(), 6) +
                  ",\"speed\":" + String(gps.speed.kmph(), 1) +
                  ",\"ts\":{\".sv\":\"timestamp\"}}";   // server fills in the exact time
    Serial.println(json);
    send("PUT",  "/car/live.json", json);      // live location (overwritten)
    send("POST", "/car/history.json", json);   // stored history (new record)
  }

  // 4. Every 5 s: show GPS status while there is no fix yet
  if (millis() - lastStatus >= 5000 && !gps.location.isValid()) {
    lastStatus = millis();
    Serial.printf("Waiting for GPS fix... satellites: %d, chars received: %lu\n",
                  gps.satellites.value(), gps.charsProcessed());
  }
}
