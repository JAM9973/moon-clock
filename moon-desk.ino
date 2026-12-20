// 4단계: Wi-Fi로 시각을 맞춰 지금의 달과 24시간 고리를 보여준다.
#include <esp_system.h>
#include <time.h>

#include "src/astro/moon.hpp"
#include "src/astro/sun_times.hpp"
#include "src/display/MoonDisplay.hpp"
#include "src/render/day_ring.hpp"
#include "src/render/moon_image.hpp"
#include "src/timekeeping/network_time.hpp"
#include "src/timekeeping/sync_status.hpp"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

enum class Screen { None, Moon, Warning };

static MoonDisplay lcd;
static timekeeping::SyncStatus syncStatus;
static Screen shown = Screen::None;
static int64_t lastMinute = -1;

// 달과 고리를 한 줄씩 합쳐 보내므로 서로 덮거나 깜빡이지 않는다.
static void drawScreen(const render::MoonImage& moon, const render::DayRing& ring) {
  static lgfx::rgb888_t line[render::kScreenSize];
  for (int y = 0; y < render::kScreenSize; ++y) {
    for (int x = 0; x < render::kScreenSize; ++x) {
      const render::Rgb c = ring.over(render::moonOnScreen(moon, x, y), x, y);
      line[x] = lgfx::rgb888_t(c.r, c.g, c.b);
    }
    lcd.pushImage(0, y, render::kScreenSize, 1, line);
  }
}

static void showWarning() {
  lcd.fillScreen(TFT_BLACK);
  lcd.setFont(&fonts::efontKR_24);  // 임시 글꼴
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  lcd.drawString("시간 확인 필요", 120, 120);
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // 맥이 연결되지 않아도 멈추지 않게 한다
  lcd.init();
  lcd.setColorDepth(24);  // 어두운 부분의 계단 현상을 줄인다
  lcd.fillScreen(TFT_BLACK);
  lcd.setBrightness(255);
  timekeeping::beginNetworkTime(WIFI_SSID, WIFI_PASSWORD);
}

void loop() {
  const int64_t uptime = timekeeping::uptimeSeconds();
  if (timekeeping::pollNetworkTime()) {
    syncStatus.synced(uptime);
    Serial.printf("ntp synced uptime=%llds\n", static_cast<long long>(uptime));
  }

  // 켜진 직후 20초는 시각을 맞추는 중이므로 경고 대신 검은 화면으로 기다린다.
  const bool waiting = !syncStatus.everSynced() && uptime < 20 && WIFI_SSID[0] != '\0';
  const bool trusted = syncStatus.trusted(uptime);
  const int64_t minute = uptime / 60;
  const Screen wanted = trusted ? Screen::Moon : waiting ? Screen::None : Screen::Warning;

  if (wanted != shown || minute != lastMinute) {
    if (wanted == Screen::Moon) {
      const time_t now = time(nullptr);
      const auto state = astro::moonState(now);
      const auto sun = astro::sunTimes(now, astro::kSeoul);
      const int rise = astro::secondsOfKstDay(sun.rise), set = astro::secondsOfKstDay(sun.set);
      const uint32_t started = millis();
      drawScreen(render::MoonImage(state), render::DayRing(rise, set, astro::secondsOfKstDay(now)));
      const uint32_t drawMs = millis() - started;
      const time_t kst = now + astro::kKstOffset;
      struct tm t;
      gmtime_r(&kst, &t);
      Serial.printf("moon %04d-%02d-%02d %02d:%02d KST elongation=%.2f lit=%.3f sun=%02d:%02d-%02d:%02d draw=%ums\n", t.tm_year + 1900, t.tm_mon + 1,
                    t.tm_mday, t.tm_hour, t.tm_min, state.elongation, state.illuminated,
                    rise / 3600, rise / 60 % 60, set / 3600, set / 60 % 60, static_cast<unsigned>(drawMs));
    } else if (wanted == Screen::Warning && shown != Screen::Warning) {
      showWarning();
      Serial.println("warning shown");
    }
    // 맥북 잠자기 때 전원이 끊겼는지 uptime과 reset으로 알 수 있다.
    Serial.printf("status uptime=%llds reset=%d heap=%u\n", static_cast<long long>(uptime),
                  static_cast<int>(esp_reset_reason()), static_cast<unsigned>(ESP.getFreeHeap()));
    shown = wanted;
    lastMinute = minute;
  }
  delay(50);
}
