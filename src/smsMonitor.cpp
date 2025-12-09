#include "smsMonitor.h"
#include "config.h"
#include "logger.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

SmsMonitor::SmsMonitor(AuthCredentials* authPtr, unsigned long interval) 
  : auth(authPtr), checkInterval(interval), isRunning(false), lastCheck(0) {}

void SmsMonitor::begin() {
  isRunning = SMS_SCHEDULER_ENABLED;
  if (isRunning) {
    logger.info("SMS monitor started", "Interval: " + String(checkInterval) + "ms");
  }
}

void SmsMonitor::stop() {
  isRunning = false;
  logger.info("SMS monitor stopped");
}

void SmsMonitor::update() {
  if (!isRunning) {
    logger.debug("SMS monitor not running");
    return;
  }

  if (!auth->isValid) {
    logger.debug("Auth not valid");
    return;
  }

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
  logger.debug("SMS fetch HTTP code: " + String(httpCode));

  if (httpCode == HTTP_CODE_OK || httpCode == 299) {
    String response = http.getString();
    logger.debug("SMS response: " + response.substring(0, 200));

    DynamicJsonDocument doc(2048);
    DeserializationError error = deserializeJson(doc, response);

    if (error) {
      logger.error("JSON parse error: ", error.c_str());
    } else if (doc["FunctionResult"]["SMSList"].is<JsonArray>()) {
      JsonArray smsArray = doc["FunctionResult"]["SMSList"];
      processUnreadSms(smsArray);
    } else {
      logger.debug("No SMS list in response");
    }
  } else {
    logger.error("SMS fetch failed", "HTTP " + String(httpCode));
  }
  
  http.end();
}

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
      
      logger.info("New SMS: " + message.smsId + " from " + message.sender);
      logger.info("Content: " + message.content);
      
      // Send notifications
      if (DISCORD_WEBHOOK_ENABLED) {
        sendDiscordNotification(message);
      }
      if (NTFY_ENABLED) {
        sendNtfyNotification(message);
      }

      markSmsAsRead(message.smsId);
    }
  }
  
  if (unreadCount == 0) {
    logger.debug("No unread messages");
  } else {
    logger.info("Found unread messages", String(unreadCount));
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
    logger.debug("Marked SMS " + smsId + " as read");
  }
  
  http.end();
}

void SmsMonitor::sendDiscordNotification(const SMS& sms) {
  if (!DISCORD_WEBHOOK_ENABLED) {
    logger.debug("Discord webhook disabled");
    return;
  }

  logger.debug("Sending Discord notification...");

  // Create secure client with proper buffer allocation
  WiFiClientSecure* client = new WiFiClientSecure();
  if (!client) {
    logger.error("Failed to allocate secure client");
    return;
  }

  // Skip certificate verification (required for setInsecure to work properly)
  client->setInsecure();

  HTTPClient https;
  https.setTimeout(15000); // 15 second timeout

  if (!https.begin(*client, DISCORD_WEBHOOK_URL)) {
    logger.error("Failed to begin HTTPS connection");
    delete client;
    return;
  }

  https.addHeader("Content-Type", "application/json");
  
  DynamicJsonDocument payload(2048);
  JsonArray embedsArray = payload.createNestedArray("embeds");
  JsonObject embed = embedsArray.createNestedObject();
  
  embed["title"] = "📱 New SMS Message";
  embed["color"] = 3447003;
  
  JsonArray fields = embed.createNestedArray("fields");
  
  JsonObject field1 = fields.createNestedObject();
  field1["name"] = "From";
  field1["value"] = sms.sender;
  field1["inline"] = true;
  
  JsonObject field2 = fields.createNestedObject();
  field2["name"] = "SMS ID";
  field2["value"] = sms.smsId;
  field2["inline"] = true;
  
  JsonObject field3 = fields.createNestedObject();
  field3["name"] = "Time";
  field3["value"] = sms.dateTime;
  field3["inline"] = false;
  
  JsonObject field4 = fields.createNestedObject();
  field4["name"] = "Message";
  field4["value"] = sms.content;
  field4["inline"] = false;
  
  String payloadStr;
  serializeJson(payload, payloadStr);
  
  int httpCode = https.POST(payloadStr);
  logger.debug("Discord HTTP code: " + String(httpCode));

  if (httpCode == 204 || httpCode == 200) {
    logger.info("Discord notification sent for SMS " + sms.smsId);
  } else if (httpCode > 0) {
    String response = https.getString();
    logger.error("Discord notification failed", "HTTP " + String(httpCode) + ": " + response.substring(0, 100));
  } else {
    logger.error("Discord connection failed", "Error: " + String(httpCode));
  }

  https.end();
  delete client;
}

void SmsMonitor::sendNtfyNotification(const SMS& sms) {
  if (!NTFY_ENABLED) {
    return;
  }

  logger.debug("Sending ntfy notification...");

  HTTPClient http;
  String url = "http://" + String(NTFY_SERVER) + "/" + String(NTFY_TOPIC);

  if (!http.begin(url)) {
    logger.error("Failed to begin ntfy HTTP connection");
    return;
  }

  // ntfy.sh supports simple POST with text body or JSON
  // Using JSON for rich formatting
  http.addHeader("Content-Type", "application/json");

  DynamicJsonDocument payload(1024);
  payload["topic"] = NTFY_TOPIC;
  payload["title"] = "📱 New SMS from " + sms.sender;
  payload["message"] = String("Time: ") + sms.dateTime + "\n\n" + sms.content;
  payload["priority"] = 4; // High priority
  payload["tags"] = "incoming_envelope,+1";

  String payloadStr;
  serializeJson(payload, payloadStr);

  int httpCode = http.POST(payloadStr);
  logger.debug("ntfy HTTP code: " + String(httpCode));

  if (httpCode == 200) {
    logger.info("ntfy notification sent for SMS " + sms.smsId);
  } else if (httpCode > 0) {
    String response = http.getString();
    logger.error("ntfy notification failed", "HTTP " + String(httpCode) + ": " + response.substring(0, 100));
  } else {
    logger.error("ntfy connection failed", "Error: " + String(httpCode));
  }

  http.end();
}
