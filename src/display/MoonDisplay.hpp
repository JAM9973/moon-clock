// GC9A01 240x240 원형 화면의 배선과 LovyanGFX 설정
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

namespace pins {
constexpr int SCLK = 4;  // 노랑
constexpr int MOSI = 6;  // 초록
constexpr int CS = 7;    // 보라
constexpr int DC = 5;    // 파랑
constexpr int RST = 9;   // 흰색 (핀을 세어 판단한 값)
constexpr int BL = 2;    // 주황 (핀을 세어 판단한 값)
}  // namespace pins

class MoonDisplay : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;

 public:
  MoonDisplay() {
    {
      auto c = bus_.config();
      c.spi_host = SPI2_HOST;
      c.freq_write = 40000000;
      c.pin_sclk = pins::SCLK;
      c.pin_mosi = pins::MOSI;
      c.pin_miso = -1;
      c.pin_dc = pins::DC;
      bus_.config(c);
      panel_.setBus(&bus_);
    }
    {
      auto c = panel_.config();
      c.pin_cs = pins::CS;
      c.pin_rst = pins::RST;
      c.pin_busy = -1;
      c.panel_width = 240;
      c.panel_height = 240;
      c.readable = false;
      c.invert = true;      // 색이 반전되어 보이면 바꾼다
      c.rgb_order = false;  // 빨강과 파랑이 서로 바뀌면 바꾼다
      c.bus_shared = false;
      panel_.config(c);
    }
    {
      auto c = light_.config();
      c.pin_bl = pins::BL;
      c.invert = false;
      c.freq = 20000;
      c.pwm_channel = 7;
      light_.config(c);
      panel_.setLight(&light_);
    }
    setPanel(&panel_);
  }
};
