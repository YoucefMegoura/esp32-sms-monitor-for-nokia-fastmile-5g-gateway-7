#include <Arduino.h>
#include <time.h>
#include "config.h"
#include "logger.h"
#include "wifiManager.h"
#include "routerAuth.h"
#include "smsMonitor.h"

AuthCredentials routerAuth;
SmsMonitor* smsMonitor = nullptr;

void setupTime() {
  logger.info("Setting up time via NTP...");
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  
  int attempts = 0;
  time_t now = time(nullptr);
  
  while (now < 24 * 3600 && attempts < 30) {
    delay(500);
    now = time(nullptr);
    attempts++;
    Serial.print(".");
  }
  
  if (now > 24 * 3600) {
    logger.info("Time synchronized");
  } else {
    logger.warn("Time sync timeout, continuing with system time");
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n");
  logger.info("=== Router SMS Monitor for ESP32 ===");
  logger.info("Starting up...");
  logger.info("Free heap:", String(ESP.getFreeHeap()));
  
  // Connect to WiFi first
  if (!WifiManager::connect(WIFI_SSID, WIFI_PASSWORD)) {
    logger.error("Failed to connect to WiFi");
    logger.info("Retrying WiFi connection in 10 seconds...");
    delay(10000);
    if (!WifiManager::connect(WIFI_SSID, WIFI_PASSWORD)) {
      logger.error("WiFi connection failed after retry");
      return;
    }
  }
  
  // Setup time after WiFi is connected
  setupTime();
  
  // Authenticate with router
  logger.info("Attempting router authentication...");
  routerAuth = RouterAuth::authenticate(ROUTER_HOSTNAME, ROUTER_USERNAME, ROUTER_PASSWORD);
  
  if (!routerAuth.isValid) {
    logger.error("Failed to authenticate with router");
    logger.info("Retrying authentication in 10 seconds...");
    delay(10000);
    routerAuth = RouterAuth::authenticate(ROUTER_HOSTNAME, ROUTER_USERNAME, ROUTER_PASSWORD);
    
    if (!routerAuth.isValid) {
      logger.error("Router authentication failed after retry");
      return;
    }
  }
  
  logger.info("Router authenticated successfully!");
  logger.info("SID:", routerAuth.sid);
  
  // Initialize SMS monitor
  smsMonitor = new SmsMonitor(&routerAuth, SMS_CHECK_INTERVAL);
  smsMonitor->begin();
  
  logger.info("=== System initialized and ready ===");
}

void loop() {
  // Check WiFi connection
  if (!WifiManager::isConnected()) {
    logger.warn("WiFi disconnected, attempting reconnection...");
    delay(5000);
    WifiManager::connect(WIFI_SSID, WIFI_PASSWORD);
    return;
  }
  
  // Update SMS monitor
  if (smsMonitor && routerAuth.isValid) {
    smsMonitor->update();
  }
  
  delay(100);
}
