#ifndef CONFIG_H
#define CONFIG_H

// WiFi Configuration
#define WIFI_SSID "YourWiFiName"
#define WIFI_PASSWORD "YourWiFiPassword"

// Router Configuration
#define ROUTER_HOSTNAME "192.168.1.1"
#define ROUTER_USERNAME "admin"
#define ROUTER_PASSWORD "YourRouterPassword"

// SMS Scheduler Configuration
#define SMS_CHECK_INTERVAL 600000  // Check interval in milliseconds (600000 = 10 minutes)
#define SMS_SCHEDULER_ENABLED true

// Notification Configuration - ntfy.sh
#define NTFY_ENABLED true
#define NTFY_SERVER "ntfy.sh"
#define NTFY_TOPIC "your-unique-sms-topic-123"  // Change to your unique topic name

// Logging Configuration
#define LOG_LEVEL 1 // 0: error only, 1: warn, 2: info, 3: debug

// Telnet Debug Configuration
#define TELNET_DEBUG_ENABLED true
#define TELNET_PORT 23

#endif
