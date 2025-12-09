#include "routerAuth.h"
#include "config.h"
#include "logger.h"
#include <WiFiClient.h>
#include <HTTPClient.h>
#include <mbedtls/sha256.h>
#include <mbedtls/base64.h>

String RouterAuth::sha256Hash(const String& input) {
  uint8_t hash[32];
  mbedtls_sha256_context ctx;
  mbedtls_sha256_init(&ctx);
  mbedtls_sha256_starts(&ctx, 0);
  mbedtls_sha256_update(&ctx, (uint8_t*)input.c_str(), input.length());
  mbedtls_sha256_finish(&ctx, hash);
  mbedtls_sha256_free(&ctx);
  
  // Convert to hex string
  String result = "";
  for (int i = 0; i < 32; i++) {
    if (hash[i] < 16) result += "0";
    result += String(hash[i], HEX);
  }
  return result;
}

String RouterAuth::base64Encode(const uint8_t* data, size_t len) {
  size_t outLen = 0;
  mbedtls_base64_encode(NULL, 0, &outLen, data, len);
  
  uint8_t buffer[outLen + 1];
  mbedtls_base64_encode(buffer, outLen + 1, &outLen, data, len);
  
  return String((const char*)buffer);
}

String RouterAuth::base64urlEscape(const String& b64) {
  String result = b64;
  result.replace("+", "-");
  result.replace("/", "_");
  result.replace("=", ".");
  return result;
}

// Percent-encode for application/x-www-form-urlencoded
String RouterAuth::urlEncode(const String& input) {
  String out;
  const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < input.length(); ++i) {
    char c = input.charAt(i);
    if ((c >= 'A' && c <= 'Z') ||
        (c >= 'a' && c <= 'z') ||
        (c >= '0' && c <= '9') ||
        c == '-' || c == '_' || c == '.' || c == '~') {
      out += c;
    } else if (c == ' ') {
      out += '+';
    } else {
      out += '%';
      out += hex[(c >> 4) & 0x0F];
      out += hex[c & 0x0F];
    }
  }
  return out;
}

// Computes SHA-256 over input and returns Base64URL-escaped string of raw digest
String RouterAuth::sha256Base64Url(const String& input) {
  uint8_t hash[32];
  mbedtls_sha256_context ctx;
  mbedtls_sha256_init(&ctx);
  mbedtls_sha256_starts(&ctx, 0);
  mbedtls_sha256_update(&ctx, (const unsigned char*)input.c_str(), input.length());
  mbedtls_sha256_finish(&ctx, hash);
  mbedtls_sha256_free(&ctx);

  String b64 = base64Encode(hash, sizeof(hash));
  return base64urlEscape(b64);
}

AuthCredentials RouterAuth::authenticate(const String& hostname, const String& username, const String& password) {
  AuthCredentials result = {hostname, "", "", "", false};
  
  try {
    logger.info("Authenticating with router...");
    
    // Get nonce
    DynamicJsonDocument nonceDoc(1024);
    if (!makeRequest(hostname, "/login_web_app.cgi?nonce", "GET", nonceDoc)) {
      logger.error("Failed to get nonce");
      return result;
    }
    
    if (!nonceDoc.containsKey("nonce")) {
      logger.error("Nonce not found in response");
      logger.debug("Response keys: " + String(nonceDoc.size()));
      return result;
    }
    
    String nonce = nonceDoc["nonce"].as<String>();
    String randomKey = nonceDoc["randomKey"].as<String>();
    int iterations = nonceDoc["iterations"].as<int>();
    
    logger.debug("Got nonce, iterations: " + String(iterations));
    logger.debug("Nonce: " + nonce);
    logger.debug("RandomKey: " + randomKey);

    String nonceUrl = base64urlEscape(nonce);

    // Create user hash: Base64URL(SHA256(username:nonce))
    String userHashInput = username + ":" + nonce;
    String userHash = sha256Base64Url(userHashInput);
    logger.debug("UserHash: " + userHash);
    
    // Get salt
    // Build salt request body (URL-encoded)
    String saltPostBody = "userhash=" + urlEncode(userHash) + "&nonce=" + urlEncode(nonceUrl);
    DynamicJsonDocument saltDoc(1024);
    if (!makeRequest(hostname, "/login_web_app.cgi?salt", "POST", saltDoc, saltPostBody)) {
      logger.error("Failed to get salt");
      return result;
    }
    
    if (!saltDoc.containsKey("alati")) {
      logger.error("Salt not found in response");
      return result;
    }
    
    String salt = saltDoc["alati"].as<String>();
    logger.debug("Got salt: " + salt);

    // Hash password with iterations
    String hashedPassword = sha256Hash(salt + password);
    logger.debug("HashedPassword (after 1 iteration): " + hashedPassword);

    for (int i = 1; i < iterations; i++) {
      hashedPassword = sha256Hash(hashedPassword);
    }
    logger.debug("Final hashedPassword: " + hashedPassword);

    // Create response hash to match Node.js: sha256url(sha256(username, hashedPassword.toLowerCase()), nonce)
    // First: SHA256(username:hashedPassword) as regular base64 (NOT base64url)
    hashedPassword.toLowerCase();
    uint8_t hash1[32];
    mbedtls_sha256_context ctx1;
    mbedtls_sha256_init(&ctx1);
    mbedtls_sha256_starts(&ctx1, 0);
    String firstInput = username + ":" + hashedPassword;
    mbedtls_sha256_update(&ctx1, (const unsigned char*)firstInput.c_str(), firstInput.length());
    mbedtls_sha256_finish(&ctx1, hash1);
    mbedtls_sha256_free(&ctx1);
    String firstHashB64 = base64Encode(hash1, sizeof(hash1));
    logger.debug("First hash (base64): " + firstHashB64);

    // Second: SHA256(firstHashB64:nonce) as base64url
    String response = sha256Base64Url(firstHashB64 + ":" + nonce);
    logger.debug("Response: " + response);

    // Random key hash: Base64URL(SHA256(randomKey:nonce))
    String randomKeyHashInput = randomKey + ":" + nonce;
    String randomKeyHash = sha256Base64Url(randomKeyHashInput);
    logger.debug("RandomKeyHash: " + randomKeyHash);
    
    // Login
    String enckey = base64Encode((uint8_t*)"0123456789abcdef", 16);
    String enciv = base64Encode((uint8_t*)"0123456789abcdef", 16);
    
    // Use RandomKeyhash (capital R, lowercase h) to match Node.js implementation
    String loginPostBody = String("userhash=") + urlEncode(userHash) +
                           "&RandomKeyhash=" + urlEncode(randomKeyHash) +
                           "&response=" + urlEncode(response) +
                           "&nonce=" + urlEncode(nonceUrl) +
                           "&enckey=" + urlEncode(base64urlEscape(enckey)) +
                           "&enciv=" + urlEncode(base64urlEscape(enciv));
    
    logger.debug("Sending login request...");
    logger.debug("Login POST body: " + loginPostBody);
    
    DynamicJsonDocument loginDoc(1024);
    // Use login endpoint with ?salt query (same as Node.js implementation)
    if (!makeRequest(hostname, "/login_web_app.cgi?salt", "POST", loginDoc, loginPostBody)) {
      logger.error("Login request failed");
      return result;
    }
    
    if (!loginDoc.containsKey("sid")) {
      logger.error("SID not found in login response");
      logger.debug("Login response size: " + String(loginDoc.size()));
      for (auto kv : loginDoc.as<JsonObject>()) {
        logger.debug("Key: " + String(kv.key().c_str()) + " = " + kv.value().as<String>());
      }

      // Check for error response
      if (loginDoc.containsKey("result") && loginDoc.containsKey("reason")) {
        logger.error("Login failed - Result: " + loginDoc["result"].as<String>() + ", Reason: " + loginDoc["reason"].as<String>());
      }
      return result;
    }
    
    result.sid = loginDoc["sid"].as<String>();
    if (loginDoc.containsKey("token")) {
      result.token = loginDoc["token"].as<String>();
    }
    result.loginTime = String(millis());
    result.isValid = true;
    
    logger.info("Router authentication successful!");
    logger.debug("SID: " + result.sid);
    return result;
    
  } catch (const std::exception& e) {
    logger.error("Authentication error:", String(e.what()));
    return result;
  }
}

AuthCredentials RouterAuth::checkAndRefreshAuth(AuthCredentials& auth) {
  if (!auth.isValid) {
    logger.info("No authentication found, authenticating...");
    return authenticate(auth.hostname, ROUTER_USERNAME, ROUTER_PASSWORD);
  }
  
  return auth;
}

bool RouterAuth::makeRequest(const String& hostname, const String& path, const String& method, DynamicJsonDocument& doc, const String& postData) {
  try {
    HTTPClient http;
    String url = "http://" + hostname + path;
    
    logger.debug("HTTP Request: " + method + " " + url);
    
    http.begin(url);
    http.setTimeout(10000);
    // Common headers
    http.addHeader("Accept", "application/json, text/javascript, */*; q=0.01", false, false);
    // Some routers require this to accept AJAX-like requests
    http.addHeader("X-Requested-With", "XMLHttpRequest", false, false);
    // Provide a plausible Referer
    http.addHeader("Referer", String("http://") + hostname + "/index.html", false, false);
    
    int httpCode;
    if (method == "POST") {
      http.addHeader("Content-Type", "application/x-www-form-urlencoded");
      http.addHeader("Content-Length", String(postData.length()));
      httpCode = http.POST(postData);
    } else {
      httpCode = http.GET();
    }
    
    logger.debug("HTTP Code: " + String(httpCode));

    // Accept both 200 (OK) and 299 (non-standard success code used by some routers)
    if (httpCode == HTTP_CODE_OK || httpCode == 299) {
      String payload = http.getString();
      logger.debug("Payload length: " + String(payload.length()));
      
      DeserializationError error = deserializeJson(doc, payload);
      if (error) {
        logger.error("JSON parse error:", error.c_str());
        logger.debug("Payload: " + payload.substring(0, 200));
        http.end();
        return false;
      }
      http.end();
      return true;
    } else {
      String response = http.getString();
      logger.error("HTTP request failed", "Code: " + String(httpCode));
      logger.debug("Response: " + response.substring(0, 200));
      http.end();
      return false;
    }
  } catch (const std::exception& e) {
    logger.error("makeRequest error:", String(e.what()));
    return false;
  }
}
