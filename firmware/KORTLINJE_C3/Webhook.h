#pragma once
#include <Arduino.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <string.h>
// Posts event JSON to a user URL from a background task, so a slow or dead
// server never stalls the display. Drops events when the queue is full.
namespace Webhook {
struct Item { char body[112]; };
inline QueueHandle_t queue = nullptr;
inline char url[161] = "";
inline volatile uint32_t sent = 0, failed = 0;
inline volatile int lastStatus = 0;

inline void task(void *) {
  Item item;
  char target[sizeof url];
  for (;;) {
    if (xQueueReceive(queue, &item, portMAX_DELAY) != pdTRUE) continue;
    strlcpy(target, url, sizeof target);
    if (!target[0]) continue;
    esp_http_client_config_t config{};
    config.url = target;
    config.method = HTTP_METHOD_POST;
    config.timeout_ms = 4000;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) { ++failed; continue; }
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, item.body, strlen(item.body));
    const esp_err_t err = esp_http_client_perform(client);
    lastStatus = err == ESP_OK ? esp_http_client_get_status_code(client) : -1;
    if (err == ESP_OK && lastStatus < 400) ++sent;
    else ++failed;
    esp_http_client_cleanup(client);
  }
}

inline void begin() {
  if (queue) return;
  queue = xQueueCreate(8, sizeof(Item));
  if (queue) xTaskCreate(task, "webhook", 6144, nullptr, 1, nullptr);
}

inline void post(const char *json) {
  if (!queue || !url[0]) return;
  Item item;
  strlcpy(item.body, json, sizeof item.body);
  xQueueSend(queue, &item, 0);
}
}  // namespace Webhook
