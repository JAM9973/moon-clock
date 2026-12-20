#include "network_time.hpp"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <esp_timer.h>

#include <atomic>

namespace timekeeping {
namespace {

constexpr uint32_t kRetryMs = 30000;
constexpr time_t kEarliestValid = 1767225600;  // 2026-01-01. 이보다 이르면 잘못된 응답으로 본다

const char* ssid_ = "";
const char* password_ = "";
bool configured_ = false;
bool wasConnected_ = false;
uint32_t lastAttempt_ = 0;
std::atomic<bool> synced_{false};
std::atomic<int> disconnectReason_{0};

void onSync(struct timeval* tv) {
  if (tv->tv_sec >= kEarliestValid) synced_ = true;
}

void connect() {
  lastAttempt_ = millis();
  WiFi.begin(ssid_, password_);
}

}  // namespace

int64_t uptimeSeconds() { return esp_timer_get_time() / 1000000; }

void beginNetworkTime(const char* ssid, const char* password) {
  ssid_ = ssid;
  password_ = password;
  configured_ = ssid[0] != '\0';
  if (!configured_) {
    Serial.println("wifi not configured");
    return;
  }
  sntp_set_time_sync_notification_cb(onSync);
  WiFi.persistent(false);  // 비밀번호를 플래시의 설정 영역에 따로 저장하지 않는다
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);  // 재시도는 아래에서 일정한 간격으로 한다
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) { disconnectReason_ = info.wifi_sta_disconnected.reason; },
               ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  connect();
}

bool pollNetworkTime() {
  if (!configured_) return false;
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected_) {
    Serial.printf("wifi connected rssi=%d\n", WiFi.RSSI());
    disconnectReason_ = 0;
    // 다시 연결될 때마다 새로 시작해서 곧바로 시각을 맞춘다.
    configTime(0, 0, "kr.pool.ntp.org", "time.kriss.re.kr", "time.cloudflare.com");
  }
  if (!connected) {
    if (wasConnected_) lastAttempt_ = millis() - kRetryMs;  // 끊긴 직후에는 바로 다시 시도
    if (const int reason = disconnectReason_.exchange(0)) Serial.printf("wifi disconnected reason=%d\n", reason);
    if (millis() - lastAttempt_ >= kRetryMs) {
      Serial.println("wifi retry");
      WiFi.disconnect();
      connect();
    }
  }
  wasConnected_ = connected;
  return synced_.exchange(false);
}

}  // namespace timekeeping
