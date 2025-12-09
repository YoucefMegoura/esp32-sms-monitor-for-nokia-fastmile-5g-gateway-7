#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>

enum LogLevel { LOG_ERROR = 0, LOG_WARN = 1, LOG_INFO = 2, LOG_DEBUG = 3 };

class Logger {
  LogLevel currentLevel;
  unsigned long startTime;
  bool telnetEnabled;

public:
  Logger(LogLevel level = LOG_INFO) : currentLevel(level), startTime(millis()), telnetEnabled(false) {}

  void setLevel(LogLevel level) { currentLevel = level; }
  void setLogLevel(int level) {
    if (level >= 0 && level <= 3) {
      currentLevel = static_cast<LogLevel>(level);
    }
  }
  String getLevelName(int level) {
    switch(level) {
      case 0: return "ERROR";
      case 1: return "WARN";
      case 2: return "INFO";
      case 3: return "DEBUG";
      default: return "UNKNOWN";
    }
  }
  void enableTelnet(bool enabled) { telnetEnabled = enabled; }
  
  void error(const String& message, const String& data = "") {
    if (LOG_ERROR <= currentLevel) {
      printLog("ERROR", message, data);
    }
  }
  
  void warn(const String& message, const String& data = "") {
    if (LOG_WARN <= currentLevel) {
      printLog("WARN", message, data);
    }
  }
  
  void info(const String& message, const String& data = "") {
    if (LOG_INFO <= currentLevel) {
      printLog("INFO", message, data);
    }
  }
  
  void debug(const String& message, const String& data = "") {
    if (LOG_DEBUG <= currentLevel) {
      printLog("DEBUG", message, data);
    }
  }
  
private:
  void printLog(const String& level, const String& message, const String& data) {
    String timestamp = getTimestamp();
    String logLine;

    if (data.length() > 0) {
      char buffer[256];
      snprintf(buffer, sizeof(buffer), "[%s] [%s] %s %s\n",
               timestamp.c_str(), level.c_str(), message.c_str(), data.c_str());
      logLine = String(buffer);
    } else {
      char buffer[256];
      snprintf(buffer, sizeof(buffer), "[%s] [%s] %s\n",
               timestamp.c_str(), level.c_str(), message.c_str());
      logLine = String(buffer);
    }

    // Output to Serial
    Serial.print(logLine);

    // Output to Telnet if enabled
    if (telnetEnabled) {
      sendToTelnet(logLine);
    }
  }

  void sendToTelnet(const String& message);
  
  String getTimestamp() {
    time_t now = time(nullptr);
    
    // If time is not set (before 2020), use uptime instead
    if (now < 1577836800) {  // Jan 1, 2020
      unsigned long uptime = millis() / 1000;
      unsigned long hours = uptime / 3600;
      unsigned long minutes = (uptime % 3600) / 60;
      unsigned long seconds = uptime % 60;
      
      char buffer[20];
      snprintf(buffer, sizeof(buffer), "[+%02lu:%02lu:%02lu]", hours, minutes, seconds);
      return String(buffer);
    }
    
    struct tm* timeinfo = localtime(&now);
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", timeinfo);
    return String(buffer);
  }
};

extern Logger logger;

#endif
