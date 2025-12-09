#ifndef ROUTER_AUTH_H
#define ROUTER_AUTH_H

#include <Arduino.h>
#include <ArduinoJson.h>

struct AuthCredentials {
  String hostname;
  String sid;
  String token;
  String loginTime;
  bool isValid;
};

class RouterAuth {
public:
  static AuthCredentials authenticate(const String& hostname, const String& username, const String& password);
  static AuthCredentials checkAndRefreshAuth(AuthCredentials& auth);
  
private:
  static String sha256Hash(const String& input);
  static String sha256Hmac(const String& key, const String& message);
  static String base64Encode(const uint8_t* data, size_t len);
  static String base64urlEscape(const String& b64);
  // Percent-encode for application/x-www-form-urlencoded
  static String urlEncode(const String& input);
  // Computes SHA-256 over input and returns Base64URL-escaped string of raw digest
  static String sha256Base64Url(const String& input);
  static bool makeRequest(const String& hostname, const String& path, const String& method, DynamicJsonDocument& doc, const String& postData = "");
};

#endif
