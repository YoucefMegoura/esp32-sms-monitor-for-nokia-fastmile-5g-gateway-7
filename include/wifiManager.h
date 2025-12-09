#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>

class WifiManager {
public:
  static bool connect(const String& ssid, const String& password);
  static bool isConnected();
  static String getLocalIP();
  static void disconnect();
};

#endif
