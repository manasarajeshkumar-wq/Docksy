#include "alarm_audit.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>

#include "secrets.h"
#include "tunnel_root_ca.h"

struct Pickup
{
  uint32_t number;
  uint32_t liftedAtMs;
  uint32_t durationMs;
  bool warned;
};

constexpr int QUEUE_SIZE = 20;
constexpr unsigned long RETRY_MS = 5000;

static QueueHandle_t pickups = nullptr;
static uint32_t pickupNumber = 0;  // starts again at 1 after a reboot

// Returns the HTTP status, or a negative number if the API was not reached.
static int postPickup(const Pickup& p)
{
  char body[200];
  snprintf(body, sizeof(body),
           "{\"mac_address\":\"%s\",\"pickup_number\":%lu,\"lifted_at_ms\":%lu,"
           "\"duration_ms\":%lu,\"warned\":%s}",
           WiFi.macAddress().c_str(), (unsigned long)p.number,
           (unsigned long)p.liftedAtMs, (unsigned long)p.durationMs,
           p.warned ? "true" : "false");

  // The clients must be declared before http, which uses them until it is destroyed.
  NetworkClient plainClient;
  NetworkClientSecure secureClient;
  secureClient.setCACert(TUNNEL_ROOT_CA);  // check that the server is genuine
  secureClient.setHandshakeTimeout(15);
  bool isHttps = strncmp(AUDIT_URL, "https://", 8) == 0;
  NetworkClient& client = isHttps ? secureClient : plainClient;

  HTTPClient http;
  http.setConnectTimeout(3000);
  http.setTimeout(5000);
  if (!http.begin(client, AUDIT_URL)) return -1;
  http.addHeader("Content-Type", "application/json");
  int status = http.POST(body);
  if (isHttps && status < 0)
  {
    char reason[120] = "";
    if (secureClient.lastError(reason, sizeof(reason)) != 0) Serial.printf("AUDIT TLS error: %s\n", reason);
  }
  http.end();
  return status;
}

static void auditTask(void*)
{
  Pickup p;
  for (;;)
  {
    xQueueReceive(pickups, &p, portMAX_DELAY);
    for (;;)
    {
      if (WiFi.status() == WL_CONNECTED)
      {
        int status = postPickup(p);
        if (status == 201)
        {
          Serial.printf("AUDIT %lu saved\n", (unsigned long)p.number);
          break;
        }
        if (status == 400 || status == 422)  // bad data: sending it again would not help
        {
          Serial.printf("AUDIT %lu rejected: HTTP %d\n", (unsigned long)p.number, status);
          break;
        }
        Serial.printf("AUDIT %lu failed (%d), will retry\n", (unsigned long)p.number, status);
      }
      else
      {
        Serial.printf("AUDIT %lu waiting for Wi-Fi\n", (unsigned long)p.number);
      }
      vTaskDelay(pdMS_TO_TICKS(RETRY_MS));
    }
  }
}

void startAlarmAudit()
{
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  pickups = xQueueCreate(QUEUE_SIZE, sizeof(Pickup));
  if (pickups == nullptr ||
      xTaskCreatePinnedToCore(auditTask, "alarm_audit", 12288, nullptr, 1, nullptr, 0) != pdPASS)
  {
    Serial.println("AUDIT could not start");
  }
}

void auditPickup(uint32_t liftedAtMs, uint32_t durationMs, bool warned)
{
  Pickup p = {++pickupNumber, liftedAtMs, durationMs, warned};
  if (pickups == nullptr || xQueueSend(pickups, &p, 0) != pdTRUE)
  {
    Serial.printf("AUDIT %lu lost: queue unavailable or full\n", (unsigned long)p.number);
  }
}
