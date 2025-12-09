#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>

enum LogLevel { LOG_ERROR = 0, LOG_WARN = 1, LOG_INFO = 2, LOG_DEBUG = 3 };

class Logger {
private:
  LogLevel currentLevel;
  unsigned long startTime;
  
public:
  Logger(LogLevel level = LOG_INFO) : currentLevel(level), startTime(millis()) {}
  
  void setLevel(LogLevel level) { currentLevel = level; }
  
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
    if (data.length() > 0) {
      Serial.printf("[%s] [%s] %s %s\n", timestamp.c_str(), level.c_str(), message.c_str(), data.c_str());
    } else {
      Serial.printf("[%s] [%s] %s\n", timestamp.c_str(), level.c_str(), message.c_str());
    }
  }
  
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
