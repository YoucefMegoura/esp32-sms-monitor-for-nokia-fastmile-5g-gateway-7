#include <Arduino.h>
#include <time.h>
#include "config.h"
#include "logger.h"
#include "wifiManager.h"
#include "routerAuth.h"
#include "smsMonitor.h"
#include "telnetDebug.h"

AuthCredentials routerAuth;
SmsMonitor* smsMonitor = nullptr;

// ==================== TIME SYNCHRONIZATION ====================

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

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n\n");
  logger.info("=== Router SMS Monitor for ESP32 ===");
  logger.info("Starting up...");
  logger.info("Free heap: " + String(ESP.getFreeHeap()));

  // Connect to WiFi
  if (!WifiManager::connect(WIFI_SSID, WIFI_PASSWORD)) {
    logger.error("Failed to connect to WiFi, retrying in 10 seconds...");
    delay(10000);
    if (!WifiManager::connect(WIFI_SSID, WIFI_PASSWORD)) {
      logger.error("WiFi connection failed after retry, rebooting...");
      delay(2000);
      ESP.restart();
    }
  }

  // Setup time synchronization
  setupTime();

  // Authenticate with router
  logger.info("Attempting router authentication...");
  routerAuth = RouterAuth::authenticate(ROUTER_HOSTNAME, ROUTER_USERNAME, ROUTER_PASSWORD);

  if (!routerAuth.isValid) {
    logger.error("Failed to authenticate with router, retrying in 10 seconds...");
    delay(10000);
    routerAuth = RouterAuth::authenticate(ROUTER_HOSTNAME, ROUTER_USERNAME, ROUTER_PASSWORD);

    if (!routerAuth.isValid) {
      logger.error("Router authentication failed after retry, rebooting...");
      delay(2000);
      ESP.restart();
    }
  }

  logger.info("Router authenticated successfully! SID: " + routerAuth.sid);

  // Initialize SMS monitor
  smsMonitor = new SmsMonitor(&routerAuth, SMS_CHECK_INTERVAL);
  smsMonitor->begin();

  // Initialize Telnet debug server
  if (TELNET_DEBUG_ENABLED) {
    telnetDebug.begin(TELNET_PORT);
    logger.enableTelnet(true);
    logger.info("Telnet debug enabled on port " + String(TELNET_PORT));
    logger.info("Connect with: telnet " + WiFi.localIP().toString() + " " + String(TELNET_PORT));
  }

  logger.info("=== System initialized and ready ===");
}

// ==================== MAIN LOOP ====================

void loop() {
  // Check WiFi connection
  if (!WifiManager::isConnected()) {
    logger.warn("WiFi disconnected, attempting reconnection...");
    delay(5000);
    WifiManager::connect(WIFI_SSID, WIFI_PASSWORD);
    return;
  }

  // Update telnet debug server
  if (TELNET_DEBUG_ENABLED) {
    telnetDebug.loop();
  }

  // Update SMS monitor (handles re-authentication internally)
  if (smsMonitor) {
    smsMonitor->update();
  }

  delay(100);
}
