#pragma once
#include <Arduino.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <stdlib.h>
#include <string.h>

// Current conditions from Open-Meteo (no API key). The HTTPS request runs in
// its own FreeRTOS task so button polling and the display loop never block.
namespace Weather {
struct Data {
  bool valid = false;
  float temp = 0, tmax = 0, tmin = 0;
  int humidity = -1, code = -1;
  uint32_t fetchedAt = 0;   // millis() of the last successful fetch
  int httpStatus = 0;
  char error[16] = "";
};

inline Data data;
inline portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
inline volatile bool busy = false;
inline volatile bool finished = false;  // set by the task, cleared by poll()
inline char url[288];

inline bool findNumber(const char *json, const char *section, const char *key, float &out) {
  const char *start = strstr(json, section);
  if (!start) return false;
  char pattern[40];
  snprintf(pattern, sizeof pattern, "\"%s\":", key);
  const char *p = strstr(start, pattern);
  if (!p) return false;
  p += strlen(pattern);
  if (*p == '[') ++p;
  char *end = nullptr;
  float value = strtof(p, &end);
  if (end == p) return false;
  out = value;
  return true;
}

inline void task(void *) {
  static constexpr int CAPACITY = 3072;
  Data next = data;
  next.error[0] = '\0';
  const char *failure = nullptr;
  char *body = static_cast<char *>(malloc(CAPACITY));
  esp_http_client_handle_t client = nullptr;
  if (!body) failure = "MEMORY";
  else {
    esp_http_client_config_t config{};
    config.url = url;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.timeout_ms = 8000;
    client = esp_http_client_init(&config);
    if (!client) failure = "CLIENT";
    else if (esp_http_client_open(client, 0) != ESP_OK) failure = "CONNECT";
    else {
      esp_http_client_fetch_headers(client);
      next.httpStatus = esp_http_client_get_status_code(client);
      int total = 0, count;
      while (total < CAPACITY - 1 &&
             (count = esp_http_client_read(client, body + total, CAPACITY - 1 - total)) > 0)
        total += count;
      body[total] = '\0';
      float temp, humidity, code, tmax, tmin;
      if (next.httpStatus != 200) failure = "HTTP";
      else if (!findNumber(body, "\"current\":{", "temperature_2m", temp) ||
               !findNumber(body, "\"current\":{", "weather_code", code)) failure = "PARSE";
      else {
        next.valid = true;
        next.temp = temp;
        next.code = int(code);
        next.humidity = findNumber(body, "\"current\":{", "relative_humidity_2m", humidity) ? int(humidity + 0.5f) : -1;
        next.tmax = findNumber(body, "\"daily\":{", "temperature_2m_max", tmax) ? tmax : temp;
        next.tmin = findNumber(body, "\"daily\":{", "temperature_2m_min", tmin) ? tmin : temp;
        next.fetchedAt = millis();
      }
    }
  }
  if (client) { esp_http_client_close(client); esp_http_client_cleanup(client); }
  free(body);
  if (failure) snprintf(next.error, sizeof next.error, "%s", failure);
  portENTER_CRITICAL(&lock);
  data = next;
  portEXIT_CRITICAL(&lock);
  finished = true;
  busy = false;
  vTaskDelete(nullptr);
}

inline bool start(const String &lat, const String &lon) {
  if (busy || lat.isEmpty() || lon.isEmpty()) return false;
  snprintf(url, sizeof url,
           "https://api.open-meteo.com/v1/forecast?latitude=%s&longitude=%s"
           "&current=temperature_2m,relative_humidity_2m,weather_code"
           "&daily=temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=1",
           lat.c_str(), lon.c_str());
  busy = true;
  finished = false;
  if (xTaskCreate(task, "weather", 8192, nullptr, 1, nullptr) != pdPASS) {
    busy = false;
    return false;
  }
  return true;
}

inline Data snapshot() {
  portENTER_CRITICAL(&lock);
  Data copy = data;
  portEXIT_CRITICAL(&lock);
  return copy;
}

inline void clear() {
  portENTER_CRITICAL(&lock);
  data = Data{};
  portEXIT_CRITICAL(&lock);
}

// WMO weather interpretation codes -> sun / cloud / rain / snow.
inline const char *condition(int code) {
  if (code < 0) return "";
  if (code <= 1) return "sun";
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return "snow";
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82) || code >= 95) return "rain";
  return "cloud";
}
}  // namespace Weather
