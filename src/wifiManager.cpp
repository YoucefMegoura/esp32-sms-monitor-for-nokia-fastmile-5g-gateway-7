#include "wifiManager.h"
#include "logger.h"

bool WifiManager::connect(const String& ssid, const String& password) {
  logger.info("Connecting to WiFi:", ssid);
  WiFi.begin(ssid.c_str(), password.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    logger.info("WiFi connected, IP:", getLocalIP());
    return true;
  } else {
    logger.error("WiFi connection failed");
    return false;
  }
}

bool WifiManager::isConnected() {
  return WiFi.status() == WL_CONNECTED;
}

String WifiManager::getLocalIP() {
  return WiFi.localIP().toString();
}

void WifiManager::disconnect() {
  WiFi.disconnect(true);
  logger.info("WiFi disconnected");
}
