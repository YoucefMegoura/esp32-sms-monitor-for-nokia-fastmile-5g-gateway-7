#include "smsMonitor.h"
#include "config.h"
#include "logger.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// ==================== CONSTRUCTOR & INITIALIZATION ====================

SmsMonitor::SmsMonitor(AuthCredentials* authPtr, unsigned long interval)
  : auth(authPtr), checkInterval(interval), isRunning(false), lastCheck(0), consecutiveErrors(0) {}

void SmsMonitor::begin() {
  isRunning = SMS_SCHEDULER_ENABLED;
  if (isRunning) {
    logger.info("SMS monitor started - Interval: " + String(checkInterval) + "ms");
  }
}

void SmsMonitor::stop() {
  isRunning = false;
  logger.info("SMS monitor stopped");
}

// ==================== MAIN UPDATE LOOP ====================

void SmsMonitor::update() {
  if (!isRunning) {
    return;
  }

  // Check and refresh authentication if needed
  if (!auth->isValid) {
    logger.warn("Session invalid, attempting re-authentication...");
    *auth = RouterAuth::checkAndRefreshAuth(*auth);

    if (!auth->isValid) {
      logger.error("Re-authentication failed");
      consecutiveErrors++;

      // Reboot after multiple consecutive re-auth failures
      if (consecutiveErrors >= MAX_ERRORS_BEFORE_REBOOT) {
        logger.error("Max authentication failures reached, rebooting ESP32...");
        delay(2000);
        ESP.restart();
      }
      return;
    }

    logger.info("Re-authentication successful");
    consecutiveErrors = 0;
  }

  // Check if it's time to fetch SMS
  unsigned long currentTime = millis();
  if (currentTime - lastCheck < checkInterval) {
    return;
  }

  logger.info("Checking for SMS messages...");
  lastCheck = currentTime;

  // Fetch SMS list from router
  HTTPClient http;
  String url = "http://" + auth->hostname + "/service_function_web_app.cgi";

  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Cookie", "sid=" + auth->sid);

  DynamicJsonDocument payload(1024);
  payload["version"] = 1;
  payload["id"] = 1;
  payload["interface"] = "Nokia.GenericService";
  payload["service"] = "OAM";
  payload["function"] = "GetSMSList";
  payload["csrf_token"] = auth->token;
  JsonArray paralist = payload.createNestedArray("paralist");

  String payloadStr;
  serializeJson(payload, payloadStr);

  int httpCode = http.POST(payloadStr);

  if (httpCode == HTTP_CODE_OK || httpCode == 299) {
    handleSmsResponse(http.getString());
    consecutiveErrors = 0; // Reset on success
  } else if (httpCode == 401 || httpCode == 403) {
    logger.warn("Authentication error (HTTP " + String(httpCode) + "), invalidating session");
    auth->isValid = false;
    lastCheck = 0; // Immediate retry
  } else if (httpCode == 500) {
    handle500Error(http.getString());
  } else {
    logger.error("SMS fetch failed - HTTP " + String(httpCode));
  }

  http.end();
}

// ==================== RESPONSE HANDLERS ====================

void SmsMonitor::handleSmsResponse(const String& response) {
  DynamicJsonDocument doc(2048);
  DeserializationError error = deserializeJson(doc, response);

  if (error) {
    logger.error("JSON parse error: " + String(error.c_str()));
    return;
  }

  // Check for API-level errors
  if (doc["result"].as<int>() != 0) {
    String reason = doc["reason"].as<String>();
    logger.warn("SMS API error - Result: " + String(doc["result"].as<int>()) + ", Reason: " + reason);
    auth->isValid = false;
    lastCheck = 0; // Immediate retry
    return;
  }

  // Process SMS list
  if (doc["FunctionResult"]["SMSList"].is<JsonArray>()) {
    JsonArray smsArray = doc["FunctionResult"]["SMSList"];
    processUnreadSms(smsArray);
  }
}

void SmsMonitor::handle500Error(const String& response) {
  consecutiveErrors++;
  logger.error("HTTP 500 Internal Server Error [" + String(consecutiveErrors) +
               "/" + String(MAX_ERRORS_BEFORE_REBOOT) + "]");

  // Check if we should reboot
  if (consecutiveErrors >= MAX_ERRORS_BEFORE_REBOOT) {
    logger.error("Max consecutive errors reached, rebooting ESP32...");
    delay(2000);
    ESP.restart();
  }

  // Invalidate session and retry
  auth->isValid = false;
  lastCheck = 0;
}

// ==================== SMS PROCESSING ====================

void SmsMonitor::processUnreadSms(JsonArray& smsArray) {
  int unreadCount = 0;

  for (JsonObject sms : smsArray) {
    if (sms["SMSUnread"] == true) {
      unreadCount++;
      SMS message;
      message.smsId = sms["SMSID"].as<String>();
      message.sender = sms["SMSSender"].as<String>();
      message.dateTime = sms["SMSDateTime"].as<String>();
      message.content = sms["SMSContent"].as<String>();
      message.unread = true;

      logger.info("New SMS from " + message.sender + ": " + message.content);

      // Send notifications
      if (NTFY_ENABLED) {
        sendNtfyNotification(message);
      }

      // Mark as read
      markSmsAsRead(message.smsId);
    }
  }

  if (unreadCount == 0) {
    logger.info("No unread messages");
  } else {
    logger.info("Processed " + String(unreadCount) + " unread message(s)");
  }
}

void SmsMonitor::markSmsAsRead(const String& smsId) {
  HTTPClient http;
  String url = "http://" + auth->hostname + "/service_function_web_app.cgi";

  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Cookie", "sid=" + auth->sid);

  DynamicJsonDocument payload(1024);
  payload["version"] = 1;
  payload["id"] = 1;
  payload["interface"] = "Nokia.GenericService";
  payload["service"] = "OAM";
  payload["function"] = "SetSMSState";
  payload["csrf_token"] = auth->token;
  JsonArray paralist = payload.createNestedArray("paralist");
  JsonObject obj1 = paralist.createNestedObject();
  obj1["SMSID"] = smsId;
  JsonObject obj2 = paralist.createNestedObject();
  obj2["SMSUnread"] = false;

  String payloadStr;
  serializeJson(payload, payloadStr);

  int httpCode = http.POST(payloadStr);
  if (httpCode == HTTP_CODE_OK) {
    logger.info("Marked SMS " + smsId + " as read");
  }

  http.end();
}

// ==================== NOTIFICATIONS ====================

void SmsMonitor::sendNtfyNotification(const SMS& sms) {
  if (!NTFY_ENABLED) {
    return;
  }

  HTTPClient http;
  String url = "http://" + String(NTFY_SERVER) + "/" + String(NTFY_TOPIC);

  if (!http.begin(url)) {
    logger.error("Failed to begin ntfy HTTP connection");
    return;
  }

  // Set ntfy headers for beautiful formatting
  http.addHeader("Title", "SMS from " + sms.sender);
  http.addHeader("Priority", "high");
  http.addHeader("Tags", "speech_balloon");

  // Create message body
  String message = "";
  message += "From: " + sms.sender + "\n";
  message += "Time: " + sms.dateTime + "\n";
  message += "ID: " + sms.smsId + "\n\n";
  message += sms.content;

  int httpCode = http.POST(message);

  if (httpCode == 200 || httpCode == 204) {
    logger.info("Notification sent successfully");
  } else {
    logger.error("Notification failed - HTTP " + String(httpCode));
  }

  http.end();
}
