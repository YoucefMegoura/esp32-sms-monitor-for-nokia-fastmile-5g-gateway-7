#ifndef TELNET_DEBUG_H
#define TELNET_DEBUG_H

#include <Arduino.h>
#include <ESPTelnet.h>

class TelnetDebug {
  ESPTelnet telnet;
  bool isConnected;
  unsigned long lastHeartbeat;
  static const unsigned long HEARTBEAT_INTERVAL = 30000; // 30 seconds

public:
  TelnetDebug();

  void begin(uint16_t port = 23);
  void stop();
  void loop();

  bool hasClient();
  void print(const String& message);
  void println(const String& message);
  void printf(const char* format, ...);

  // Command handling
  void handleCommand(const String& command);

  // Callback methods (public for static callback forwarding)
  void onConnect(String ip);
  void onDisconnect(String ip);
  void onInput(String str);

private:
  void sendWelcomeMessage();
  void showHelp();
  void showStatus();
  void sendHeartbeat();
};

extern TelnetDebug telnetDebug;

#endif
