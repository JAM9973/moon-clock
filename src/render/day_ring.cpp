#include "day_ring.hpp"

#include <cmath>

namespace render {
namespace {

constexpr float kPi = 3.14159265f;
constexpr float kInner = 111, kOuter = 114;  // 고리의 안쪽과 바깥쪽 반지름
constexpr float kSunRadius = 4.5f;
constexpr float kSunGap = 2;  // 해 둘레에 비워 두는 폭

constexpr Rgb kDay{168, 172, 180}, kNight{44, 47, 54};
constexpr Rgb kSunUp{255, 255, 255}, kSunDown{120, 124, 134};
constexpr Rgb kBlack{0, 0, 0};

float angleOf(int seconds) { return (seconds - 43200) * (2 * kPi / 86400); }

// 경계에서 안쪽으로 들어온 거리(픽셀)를 덮는 비율로 바꿔 계단 현상을 없앤다.
float coverage(float inside) { return std::fmin(1.0f, std::fmax(0.0f, inside + 0.5f)); }

Rgb mix(Rgb a, Rgb b, float t) {
  const auto one = [t](uint8_t p, uint8_t q) { return static_cast<uint8_t>(p + (q - p) * t + 0.5f); };
  return {one(a.r, b.r), one(a.g, b.g), one(a.b, b.b)};
}

}  // namespace

Rgb moonOnScreen(const MoonImage& moon, int x, int y) {
  const int col = x - (kCenter - kMoonRadius), row = y - (kCenter - kMoonRadius);
  if (col < 0 || row < 0 || col >= kMoonSize || row >= kMoonSize) return kBlack;
  return moon.pixel(col, row);
}

DayRing::DayRing(int rise, int set, int now)
    : rise_(angleOf(rise)), set_(angleOf(set)), daytime_(now >= rise && now < set) {
  constexpr float kMiddle = (kInner + kOuter) / 2;
  sunX_ = kMiddle * std::sin(angleOf(now));
  sunY_ = kMiddle * std::cos(angleOf(now));
}

Rgb DayRing::over(Rgb base, int x, int y) const {
  const float dx = x - kCenter, dy = kCenter - y;
  const float r2 = dx * dx + dy * dy;
  constexpr float kNear = kInner - kSunRadius - kSunGap;
  if (r2 < kNear * kNear) return base;

  const float r = std::sqrt(r2);
  Rgb out = base;
  const float line = coverage(std::fmin(r - kInner, kOuter - r));
  if (line > 0) {
    const float angle = std::atan2(dx, dy);
    const float day = coverage(std::fmin(angle - rise_, set_ - angle) * r);
    out = mix(out, mix(kNight, kDay, day), line);
  }
  const float sun = std::hypot(dx - sunX_, dy - sunY_);
  out = mix(out, kBlack, coverage(kSunRadius + kSunGap - sun));
  return mix(out, daytime_ ? kSunUp : kSunDown, coverage(kSunRadius - sun));
}

}  // namespace render
