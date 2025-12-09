#include "telnetDebug.h"
#include "logger.h"
#include <ESP.h>

TelnetDebug telnetDebug;

// Static callback functions (required by ESPTelnet library)
void onTelnetConnect(String ip);
void onTelnetDisconnect(String ip);
void onTelnetInput(String str);

TelnetDebug::TelnetDebug() : isConnected(false), lastHeartbeat(0) {}

void TelnetDebug::begin(uint16_t port) {
  // Set up callbacks using static functions
  telnet.onConnect(onTelnetConnect);
  telnet.onDisconnect(onTelnetDisconnect);
  telnet.onInputReceived(onTelnetInput);

  // Start telnet server
  if (telnet.begin(port)) {
    Serial.println("[TELNET] Server started on port " + String(port));
  } else {
    Serial.println("[TELNET] Failed to start server");
  }
}

void TelnetDebug::stop() {
  telnet.stop();
  isConnected = false;
}

void TelnetDebug::loop() {
  telnet.loop();

  // Send periodic heartbeat to keep connection alive
  if (isConnected && (millis() - lastHeartbeat > HEARTBEAT_INTERVAL)) {
    sendHeartbeat();
  }
}

bool TelnetDebug::hasClient() {
  return telnet.isConnected();
}

void TelnetDebug::print(const String& message) {
  if (telnet.isConnected()) {
    telnet.print(message);
  }
}

void TelnetDebug::println(const String& message) {
  if (telnet.isConnected()) {
    telnet.println(message);
  }
}

void TelnetDebug::printf(const char* format, ...) {
  if (telnet.isConnected()) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    telnet.print(buffer);
  }
}

void TelnetDebug::onConnect(String ip) {
  isConnected = true;
  Serial.println("[TELNET] Client connected from: " + ip);
  sendWelcomeMessage();
  lastHeartbeat = millis();
}

void TelnetDebug::onDisconnect(String ip) {
  isConnected = false;
  Serial.println("[TELNET] Client disconnected: " + ip);
}

void TelnetDebug::onInput(String str) {
  str.trim();
  if (str.length() > 0) {
    handleCommand(str);
  }
}

void TelnetDebug::handleCommand(const String& command) {
  println("");

  if (command == "help" || command == "?") {
    showHelp();
  } else if (command == "status") {
    showStatus();
  } else if (command == "reboot" || command == "restart") {
    println("Rebooting ESP32...");
    delay(1000);
    ESP.restart();
  } else if (command == "heap") {
    println("Free Heap: " + String(ESP.getFreeHeap()) + " bytes");
  } else if (command == "uptime") {
    unsigned long uptime = millis() / 1000;
    unsigned long hours = uptime / 3600;
    unsigned long minutes = (uptime % 3600) / 60;
    unsigned long seconds = uptime % 60;
    printf("Uptime: %02lu:%02lu:%02lu\n", hours, minutes, seconds);
  } else if (command == "wifi") {
    println("WiFi Status: " + String(WiFi.isConnected() ? "Connected" : "Disconnected"));
    if (WiFi.isConnected()) {
      println("IP Address: " + WiFi.localIP().toString());
      println("RSSI: " + String(WiFi.RSSI()) + " dBm");
      println("SSID: " + WiFi.SSID());
    }
  } else if (command == "clear" || command == "cls") {
    telnet.print("\033[2J\033[H"); // ANSI clear screen
  } else if (command == "exit" || command == "quit") {
    println("Goodbye!");
    telnet.disconnectClient();
  } else if (command.startsWith("loglevel ")) {
    String level = command.substring(9);
    level.trim();
    int levelNum = level.toInt();
    if (levelNum >= 0 && levelNum <= 3) {
      logger.setLogLevel(levelNum);
      println("Log level set to " + String(levelNum) + " (" + logger.getLevelName(levelNum) + ")");
    } else {
      println("Invalid log level. Use 0-3 (0=ERROR, 1=WARN, 2=INFO, 3=DEBUG)");
    }
  } else {
    println("Unknown command: " + command);
    println("Type 'help' for available commands.");
  }

  print("\n> "); // Prompt
}

void TelnetDebug::sendWelcomeMessage() {
  println("\n");
  println("╔════════════════════════════════════════╗");
  println("║   Router SMS Monitor - Debug Console   ║");
  println("╚════════════════════════════════════════╝");
  println("");
  println("Connected to ESP32");
  println("Type 'help' for available commands");
  println("");
  print("> ");
}

void TelnetDebug::showHelp() {
  println("Available Commands:");
  println("──────────────────────────────────────");
  println("  help, ?           - Show this help message");
  println("  status            - Show system status");
  println("  heap              - Show free heap memory");
  println("  uptime            - Show system uptime");
  println("  wifi              - Show WiFi information");
  println("  loglevel <0-3>    - Set log level (0=ERROR, 1=WARN, 2=INFO, 3=DEBUG)");
  println("  reboot            - Restart the ESP32");
  println("  clear, cls        - Clear screen");
  println("  exit, quit        - Disconnect from telnet");
  println("──────────────────────────────────────");
}

void TelnetDebug::showStatus() {
  println("System Status:");
  println("──────────────────────────────────────");
  println("Free Heap: " + String(ESP.getFreeHeap()) + " bytes");
  println("WiFi: " + String(WiFi.isConnected() ? "Connected" : "Disconnected"));
  if (WiFi.isConnected()) {
    println("IP: " + WiFi.localIP().toString());
    println("RSSI: " + String(WiFi.RSSI()) + " dBm");
  }

  unsigned long uptime = millis() / 1000;
  unsigned long hours = uptime / 3600;
  unsigned long minutes = (uptime % 3600) / 60;
  unsigned long seconds = uptime % 60;
  printf("Uptime: %02lu:%02lu:%02lu\n", hours, minutes, seconds);
  println("──────────────────────────────────────");
}

void TelnetDebug::sendHeartbeat() {
  lastHeartbeat = millis();
  // Silent heartbeat - just update timestamp
}

// Static callback implementations that forward to singleton
void onTelnetConnect(String ip) {
  telnetDebug.onConnect(ip);
}

void onTelnetDisconnect(String ip) {
  telnetDebug.onDisconnect(ip);
}

void onTelnetInput(String str) {
  telnetDebug.onInput(str);
}
