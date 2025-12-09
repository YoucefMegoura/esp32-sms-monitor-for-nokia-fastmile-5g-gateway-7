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
  AuthCredentials* auth;
  unsigned long lastCheck;
  unsigned long checkInterval;
  bool isRunning;
  int consecutiveErrors;
  static const int MAX_ERRORS_BEFORE_REBOOT = 3;

public:
  SmsMonitor(AuthCredentials* authPtr, unsigned long interval = 20000);

  void begin();
  void stop();
  void update();

private:
  void handleSmsResponse(const String& response);
  void handle500Error(const String& response);
  void processUnreadSms(JsonArray& smsArray);
  void markSmsAsRead(const String& smsId);
  static void sendNtfyNotification(const SMS& sms);
};

#endif
