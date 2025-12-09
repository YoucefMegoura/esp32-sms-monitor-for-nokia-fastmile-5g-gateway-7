#ifndef SMS_MONITOR_H
#define SMS_MONITOR_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include "routerAuth.h"

struct SMS {
  String smsId;
  String sender;
  String dateTime;
  String content;
  bool unread;
};

class SmsMonitor {
private:
  AuthCredentials* auth;
  unsigned long lastCheck;
  unsigned long checkInterval;
  bool isRunning;
  
public:
  SmsMonitor(AuthCredentials* authPtr, unsigned long interval = 20000);
  
  void begin();
  void stop();
  void update();
  void setSms(JsonArray& smsArray);
  
private:
  void processUnreadSms(JsonArray& smsArray);
  void markSmsAsRead(const String& smsId);
  void sendDiscordNotification(const SMS& sms);
  void sendNtfyNotification(const SMS& sms);
};

#endif
