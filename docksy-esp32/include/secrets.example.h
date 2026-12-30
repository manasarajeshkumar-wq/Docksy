#pragma once
// Copy this file to secrets.h (git ignores it) and fill in your own values.

#define WIFI_SSID "your-wifi-name"          // must be a 2.4 GHz network
#define WIFI_PASSWORD "your-wifi-password"

// Where the API is. NOT 127.0.0.1 (on the ESP32 that is the ESP32 itself).
// Use a VS Code port forwarding address (its visibility must be Public),
// or the PC's Wi-Fi address, such as http://192.168.1.100:8000/alarm-audits
#define AUDIT_URL "https://your-tunnel-8000.use.devtunnels.ms/alarm-audits"
