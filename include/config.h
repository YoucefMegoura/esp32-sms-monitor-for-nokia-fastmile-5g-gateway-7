#ifndef CONFIG_H
#define CONFIG_H

// WiFi Configuration
#define WIFI_SSID "YM"
#define WIFI_PASSWORD "123.123.00#"

// Router Configuration
#define ROUTER_HOSTNAME "192.168.1.1"
#define ROUTER_USERNAME "admin"
#define ROUTER_PASSWORD "JST3gwWvoTg3iw"
#define ROUTER_PORT 80

// SMS Scheduler Configuration
#define SMS_CHECK_INTERVAL 60000  // milliseconds
#define SMS_SCHEDULER_ENABLED true

// Notification Configuration
// Discord (requires HTTPS - has SSL issues on ESP32)
#define DISCORD_WEBHOOK_ENABLED false
#define DISCORD_WEBHOOK_URL "https://discord.com/api/webhooks/1447594983094878414/FZXCU7mDDFQT5qt0xuBK29EIqAGbJoec11RBUxsx6HDdXwmZenTo8ayG7wQ7s-NuPOgp"

// ntfy.sh (works over HTTP - no SSL issues! Recommended)
// Install ntfy app from: https://ntfy.sh/
// Subscribe to your topic in the app to receive notifications
#define NTFY_ENABLED true
#define NTFY_TOPIC "sms_bouygues_youcef"  // Change this to something unique!
#define NTFY_SERVER "ntfy.sh"

// Logging Configuration
#define LOG_LEVEL 3  // 0: error, 1: warn, 2: info, 3: debug

#endif
