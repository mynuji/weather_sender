#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <EEPROM.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <RH_ASK.h>
#include <SPI.h>
#include "secrets.h"

// --- 설정 모드 관련 상수 ---
const int SETUP_BUTTON_PIN = 0; // 설정 모드 진입을 위한 버튼 핀 (GPIO0)
const char* AP_SSID = "WEATHER_SERVER_AP";

// --- EEPROM 관련 ---
struct WifiConfig {
  char ssid[33];
  char password[65];
  char regionCode[11];
  char apiKey[50];
};
WifiConfig wifiConfig;
const int EEPROM_SIZE = sizeof(WifiConfig);

// --- 웹 서버 및 DNS 서버 ---
WebServer server(80);
DNSServer dnsServer;

// --- RF 통신 설정 ---
struct DataPacket {
  char startMarker;
  char message[120];
  char endMarker;
};
RH_ASK driver(2000, 255, 4);

// --- 전역 변수 ---
bool setupMode = false;

// --- 함수 프로토타입 ---
void loadConfig();
void saveConfig();
void startAPMode();
void startSTAMode();
void handleRoot();
void handleSave();
void handleConfig();
void sendRfMessage(const char* message);
String getContentType(String filename);

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(SETUP_BUTTON_PIN, INPUT_PULLUP);
  EEPROM.begin(EEPROM_SIZE);
  loadConfig();

  if (!LittleFS.begin()) {
    Serial.println("An Error has occurred while mounting LittleFS");
    // 파일 시스템 마운트 실패 시 AP 모드로 강제 진입
    setupMode = true;
    startAPMode();
  } else {
    if (digitalRead(SETUP_BUTTON_PIN) == LOW || strlen(wifiConfig.ssid) == 0) {
      setupMode = true;
      startAPMode();
    } else {
      setupMode = false;
      startSTAMode();
    }
  }
}

void loop() {
  if (setupMode) {
    dnsServer.processNextRequest();
    server.handleClient();
  } else {
    if (WiFi.status() == WL_CONNECTED) {
      // ... (기존 날씨 데이터 전송 로직과 동일) ...
    } else {
      Serial.println("WiFi Disconnected. Reconnecting...");
      WiFi.begin(wifiConfig.ssid, wifiConfig.password);
      delay(5000);
    }
  }
}

void loadConfig() {
  EEPROM.get(0, wifiConfig);
  if (strlen(wifiConfig.apiKey) == 0) {
      strncpy(wifiConfig.apiKey, SECRET_API_KEY, sizeof(wifiConfig.apiKey) - 1);
  }
}

void saveConfig() {
  EEPROM.put(0, wifiConfig);
  EEPROM.commit();
}

void startAPMode() {
  Serial.println("Starting AP Mode.");
  WiFi.softAP(AP_SSID);
  IPAddress apIP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(apIP);

  dnsServer.start(53, "*", apIP);

  server.on("/config", HTTP_GET, handleConfig); // 설정 데이터 제공
  server.on("/save", HTTP_POST, handleSave);     // 설정 저장
  
  // 루트 경로 요청 시 index.html 제공
  server.on("/", HTTP_GET, []() {
    if (!handleFileRead("/index.html")) {
      server.send(404, "text/plain", "404: File Not Found");
    }
  });

  server.onNotFound([]() {
    if (!handleFileRead(server.uri())) {
      server.send(404, "text/plain", "404: File Not Found");
    }
  });

  server.begin();
  Serial.println("Web server started.");
}

void startSTAMode() {
  // ... (기존 STA 모드 시작 로직과 동일) ...
}

// 설정 데이터를 JSON으로 응답하는 핸들러
void handleConfig() {
  String json = "{";
  json += "\"ssid\":\"" + String(wifiConfig.ssid) + "\",";
  json += "\"password\":\"" + String(wifiConfig.password) + "\",";
  json += "\"regionCode\":\"" + String(wifiConfig.regionCode) + "\",";
  json += "\"apiKey\":\"" + String(wifiConfig.apiKey) + "\"}";
  server.send(200, "application/json", json);
}

void handleSave() {
  // ... (기존 저장 핸들러 로직과 동일) ...
}

// 파일 시스템에서 파일을 읽어 클라이언트에게 전송하는 함수
bool handleFileRead(String path) {
  if (path.endsWith("/")) path += "index.html";
  String contentType = getContentType(path);
  if (LittleFS.exists(path)) {
    File file = LittleFS.open(path, "r");
    server.streamFile(file, contentType);
    file.close();
    return true;
  }
  return false;
}

// 파일 확장자에 따라 MIME 타입을 반환하는 함수
String getContentType(String filename) {
  if (server.hasArg("download")) return "application/octet-stream";
  else if (filename.endsWith(".htm")) return "text/html";
  else if (filename.endsWith(".html")) return "text/html";
  else if (filename.endsWith(".css")) return "text/css";
  else if (filename.endsWith(".js")) return "application/javascript";
  else if (filename.endsWith(".png")) return "image/png";
  else if (filename.endsWith(".gif")) return "image/gif";
  else if (filename.endsWith(".jpg")) return "image/jpeg";
  else if (filename.endsWith(".ico")) return "image/x-icon";
  else if (filename.endsWith(".xml")) return "text/xml";
  else if (filename.endsWith(".pdf")) return "application/x-pdf";
  else if (filename.endsWith(".zip")) return "application/x-zip";
  else if (filename.endsWith(".gz")) return "application/x-gzip";
  return "text/plain";
}

void sendRfMessage(const char* message) {
  // ... (기존 RF 메시지 전송 로직과 동일) ...
}