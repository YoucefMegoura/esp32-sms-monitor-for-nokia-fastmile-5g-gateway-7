# 📱 Nokia FastMile 5G Gateway 7 SMS Monitor for ESP32

An ESP32-based application that monitors SMS messages from a FastMile 5G Gateway 7 router and sends push notifications to your phone via ntfy.sh. 
Perfect for monitoring OTP codes, alerts, and messages without needing physical access to the router's web interface.

```mermaid
flowchart LR
  E[ESP32<br>Client HTTP] -- HTTP GET --> R[Nokia Router<br>192.168.1.1]
  E -- POST --> N[ntfy.sh<br>Push Notifications]
```

![ESP32](https://img.shields.io/badge/ESP32-Supported-green)
![PlatformIO](https://img.shields.io/badge/PlatformIO-Compatible-blue)
![License](https://img.shields.io/badge/License-MIT-yellow)

---

## ✨ Features

- 🔐 **Secure Router Authentication** - SHA256/Base64URL-based authentication with automatic session management
- 📩 **SMS Monitoring** - Checks for new SMS messages at configurable intervals (default: 60 seconds)
- 📲 **Push Notifications** - Sends beautiful notifications to your phone via ntfy.sh (HTTP-based, no SSL issues!)
- 🔍 **Remote Debugging** - Built-in Telnet server for real-time log monitoring and system control
- 🔄 **Auto-Recovery** - Automatic re-authentication when sessions expire
- 🛡️ **Error Resilience** - Reboots automatically after 3 consecutive failures
- 📡 **WiFi Management** - Automatic reconnection on WiFi drops
- 🕐 **NTP Time Sync** - Accurate timestamps for all logs and SMS
---

## 🛠️ Hardware Requirements

- **ESP32 Development Board** (ESP32s or compatible)
- **USB Cable** for programming and power
- **WiFi Network** with internet access
- **Compatible Router** Nokia FastMile 5G Gateway 7

---

## 📋 Prerequisites

### Software
- [PlatformIO](https://platformio.org/) installed (via VSCode, CLion or CLI)
- USB-to-Serial drivers (usually automatic on modern systems)

### Notification App
- **ntfy.sh app** on your phone or desktop: [https://ntfy.sh/](https://ntfy.sh/)

---

## 🚀 Quick Start

### 1. Clone or Download the Project

```bash
git clone git@github.com:YoucefMegoura/esp32-sms-monitor-for-nokia-fastmile-5g-gateway-7.git
cd esp32-sms-monitor-for-nokia-fastmile-5g-gateway-7
```

### 2. Configure Your Settings

Edit `include/config.h` with your settings:

```cpp
// WiFi Configuration
#define WIFI_SSID "YourWiFiName"
#define WIFI_PASSWORD "YourWiFiPassword"

// Router Configuration
#define ROUTER_HOSTNAME "192.168.1.1"           // Your router's IP
#define ROUTER_USERNAME "admin"                 // Router admin username
#define ROUTER_PASSWORD "YourRouterPassword"    // Router admin password

// SMS Check Interval
#define SMS_CHECK_INTERVAL 600000  // 10 minutes (in milliseconds)

// Notification Configuration
#define NTFY_ENABLED true
#define NTFY_SERVER "ntfy.sh"
#define NTFY_TOPIC "your-unique-sms-topic-123"   // Change to something unique!

// Logging Configuration
#define LOG_LEVEL 1 // 0: error only, 1: warn, 2: info, 3: debug

// Telnet Debug Configuration
#define TELNET_DEBUG_ENABLED true
#define TELNET_PORT 23
```

### 3. Subscribe to Notifications

1. Open the **ntfy.sh app** on your phone
2. Tap **"Subscribe to topic"**
3. Enter the **same topic name** you set in `config.h`
4. Done! You'll receive notifications here

### 4. Build and Upload

Using PlatformIO CLI:
```bash
pio run --target upload --target monitor
```

Or using VSCode of CLion:
- Click the **PlatformIO icon** in the sidebar
- Select **Upload and Monitor**

### 5. Monitor the Serial Output

You should see logs like:
```
[2025-12-09T10:00:00] [INFO] === FastMile 5G Gateway 7 SMS Monitor for ESP32 ===
[2025-12-09T10:00:01] [INFO] WiFi connected, IP: 192.168.1.2
[2025-12-09T10:00:03] [INFO] Time synchronized
[2025-12-09T10:00:05] [INFO] Router authenticated successfully! SID: ABC123...
[2025-12-09T10:00:05] [INFO] SMS monitor started - Interval: 60000ms
[2025-12-09T10:00:05] [INFO] === System initialized and ready ===
```

---

## 📁 Project Structure

```
Router/
├── include/                   # Header files
│   ├── config.h               # Main configuration file
│   ├── logger.h               # Logging system with timestamps
│   ├── routerAuth.h           # Router authentication interface
│   ├── smsMonitor.h           # SMS monitoring interface
│   ├── telnetDebug.h          # Telnet monitoring interface
│   └── wifiManager.h          # WiFi connection manager
├── src/                       # Source files
│   ├── main.cpp               # Main application entry point
│   ├── logger.cpp             # Logging implementation
│   ├── routerAuth.cpp         # Router authentication logic
│   ├── smsMonitor.cpp         # SMS monitoring and notification
│   ├── telnetDebug.cpp        # Telnet morinoring logic
│   └── wifiManager.cpp        # WiFi management
├── platformio.ini             # PlatformIO configuration
└── README.md                  # This file
```
---

## 🏗️ Architecture

### System Components

#### 1. **Logger** (`logger.h/cpp`)
- Timestamped logging with multiple levels (ERROR, WARN, INFO, DEBUG)
- Shows uptime before NTP sync, ISO timestamps after
- Configurable log levels for production vs development

#### 2. **WiFi Manager** (`wifiManager.h/cpp`)
- Handles WiFi connection and reconnection
- Connection status monitoring
- IP address retrieval

#### 3. **Router Authentication** (`routerAuth.h/cpp`)
- **Multi-step authentication process:**
  1. Fetch nonce and random key from router
  2. Compute user hash: `SHA256(username:nonce)` → Base64URL
  3. Request salt from router
  4. Hash password with salt and iterations
  5. Create response hash (double SHA256 with nonce)
  6. Submit login credentials
  7. Receive SID (Session ID) and CSRF token
- **Cryptographic operations:**
  - SHA256 hashing (mbedTLS)
  - Base64 encoding/decoding
  - Base64URL escaping (replaces `+`, `/`, `=`)
  - URL encoding for form data
- **Session management:**
  - Automatic re-authentication when the session expires
  - Validates responses for errors

#### 4. **SMS Monitor** (`smsMonitor.h/cpp`)
- **Main update loop:**
  1. Check authentication validity (re-auth if needed)
  2. Wait for check interval to elapse
  3. Fetch SMS list from router API
  4. Parse and process unread messages
  5. Send notifications
  6. Mark messages as read
- **Error handling:**
  - HTTP 401/403 → Invalidate session
  - HTTP 500 → Track consecutive errors, reboot after 3 failures
  - API errors → Invalidate session and retry
- **Notification system:**
  - Uses ntfy.sh HTTP API (no SSL issues on ESP32)
  - Beautiful formatted messages with sender, time, and content
  - Clickable action button to open router interface
  - High priority notifications

#### 5. **Main Application** (`main.cpp`)
- Initialization sequence:
  1. Serial communication setup
  2. WiFi connection (with retry)
  3. NTP time synchronization
  4. Router authentication (with retry)
  5. SMS monitor startup
- Main loop:
  - WiFi connection monitoring
  - SMS monitor updates (100ms cycle)
  - Handles re-authentication automatically

---

## 🔐 Authentication Flow

```mermaid
sequenceDiagram
    participant ESP32
    participant Router

    ESP32->>Router: GET /login_web_app.cgi?nonce
    Router->>ESP32: {nonce, randomKey, iterations}

    ESP32->>ESP32: Compute userHash = SHA256(username:nonce)

    ESP32->>Router: POST /login_web_app.cgi?salt (userHash, nonce)
    Router->>ESP32: {salt}

    ESP32->>ESP32: Hash password with salt + iterations
    ESP32->>ESP32: Create response hash (double SHA256)
    ESP32->>ESP32: Create random key hash

    ESP32->>Router: POST /login_web_app.cgi?salt (login credentials)
    Router->>ESP32: {sid, token}

    ESP32->>ESP32: Store session for API requests
```

---

## 📡 API Communication

### SMS List Request
```json
POST /service_function_web_app.cgi
Headers:
  - Content-Type: application/json
  - Cookie: sid=<session_id>

Body:
{
  "version": 1,
  "id": 1,
  "interface": "Nokia.GenericService",
  "service": "OAM",
  "function": "GetSMSList",
  "csrf_token": "<token>",
  "paralist": []
}
```

### SMS List Response
```json
{
  "result": 0,
  "FunctionResult": {
    "SMSList": [
      {
        "SMSID": "1",
        "SMSUnread": true,
        "SMSSender": "+1234567890",
        "SMSDateTime": "2025-12-09T10:30:00",
        "SMSContent": "Your OTP is 123456"
      }
    ]
  }
}
```

---

## 🔔 Notification Format

When a new SMS arrives, you'll receive a notification like this:

**Title:** New SMS from +1234567890

**Message:**
```
From: +1234567890
Time: 2025-12-09T10:30:00
ID: 1

Your OTP is 123456
```
---

## 🔍 Remote Debugging via Telnet

The ESP32 includes a built-in **Telnet server** for remote debugging and monitoring.

### Connecting to Telnet

Once the ESP32 is running and connected to WiFi, you can connect remotely:

```bash
telnet 192.168.1.112 23
```

### Available Commands

Once connected, you'll see a welcome message. Available commands:

| Command          | Description                                       |
|------------------|---------------------------------------------------|
| `help` or `?`    | Show available commands                           |
| `status`         | Display system status (heap, WiFi, uptime)        |
| `heap`           | Show free heap memory                             |
| `uptime`         | Display system uptime                             |
| `wifi`           | Show WiFi status, IP address, and signal strength |
| `reboot`         | Restart the ESP32 immediately                     |
| `loglevel <0-3>` | Set log level (0=ERROR, 1=WARN, 2=INFO, 3=DEBUG)  |
| `clear` or `cls` | Clear the screen                                  |
| `exit` or `quit` | Disconnect from telnet session                    |

---

## 🐛 Troubleshooting

### WiFi Connection Issues
**Problem:** ESP32 can't connect to WiFi
**Solutions:**
- Verify SSID and password in `config.h`
- Check if WiFi network is 2.4GHz (ESP32 doesn't support 5GHz)
- Ensure router is within range
- Check serial monitor for error messages

### Authentication Failures
**Problem:** `Router authentication failed`
**Solutions:**
- Verify router IP address, username, and password
- Check if router is accessible from your network
- Try accessing `http://192.168.1.1` in a browser
- Ensure router API endpoint is `/login_web_app.cgi`

### No Notifications Received
**Problem:** SMS detected but no notification on phone
**Solutions:**
- Verify you subscribed to the correct topic in ntfy app
- Check `NTFY_TOPIC` matches in both config.h and app
- Ensure `NTFY_ENABLED` is set to `true`
- Check serial logs for "Notification sent successfully"
- Try sending a test notification: `curl -d "test" ntfy.sh/your-topic`

### HTTP 500 Errors
**Problem:** `HTTP 500 Internal Server Error [1/3]`
**Solutions:**
- Session expired - system will auto re-authenticate
- If persistent (3 times), ESP32 will reboot automatically
- Check router is not overloaded or restarting

### ESP32 Keeps Rebooting
**Problem:** System reboots repeatedly
**Solutions:**
- Check power supply (needs stable 5V, 500mA+)
- Verify USB cable quality
- Check serial logs for error patterns before reboot
- May indicate router API changes or incompatibility

---

## 📊 Log Levels

Set `LOG_LEVEL` in `config.h`:

- **0 (ERROR):** Only critical errors
- **1 (WARN):** Errors + warnings
- **2 (INFO):** Errors + warnings + info (default for production)
- **3 (DEBUG):** All messages including debug details

---


## 🤝 Contributing

Contributions are welcome! Areas for improvement:

- Support for other router models/APIs
- Additional notification services (Telegram, Pushover, etc.)
- Web interface for configuration
- SMS response/sending capabilities
- Multiple router support

---

## 📝 License

This project is open source and available under the MIT License.

---

## 🙏 Acknowledgments

- **PlatformIO** for the excellent embedded development platform
- **ntfy.sh** for free, reliable push notifications
- **ESP32 community** for extensive documentation and examples

---

## 📞 Support

If you encounter issues:

1. Check the **Troubleshooting** section above
2. Review serial monitor logs for detailed error messages
3. Ensure your router is compatible (Nokia/Alcatel-Lucent with similar API)
4. Open an issue on GitHub with logs and configuration details

---

## 🚀 Future Enhancements

- [ ] SMS sending capabilities
- [ ] Telegram bot integration
- [ ] OTA (Over-The-Air) updates

---

**Made with ❤️ for IoT enthusiasts**
