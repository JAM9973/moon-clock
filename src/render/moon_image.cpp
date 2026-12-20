#include "moon_image.hpp"

#include <cmath>

namespace render {

MoonImage::MoonImage(const astro::MoonState& s) {
  constexpr float kRad = 3.14159265f / 180.0f;
  const float i = static_cast<float>(s.phaseAngle) * kRad;
  const float chi = static_cast<float>(s.limbAngle) * kRad;
  sx_ = -std::sin(i) * std::sin(chi);
  sy_ = std::sin(i) * std::cos(chi);
  sz_ = std::cos(i);
  // 지구에서 반사된 빛은 달이 가늘수록 잘 보인다.
  earthshine_ = 0.04f + 0.07f * (1 - static_cast<float>(s.illuminated));
}

Rgb MoonImage::pixel(int col, int row) const {
  const int at = row * kMoonSize + col;
  const uint8_t* color = kMoonColor + at * 3;
  if (!(color[0] | color[1] | color[2])) return {0, 0, 0};

  const float x = static_cast<float>(col - kMoonRadius) / kMoonRadius;
  const float y = static_cast<float>(kMoonRadius - row) / kMoonRadius;
  const float r2 = x * x + y * y;
  const float z = r2 < 1 ? std::sqrt(1 - r2) : 0.0f;
  // 비스듬히 보이는 가장자리에서는 지형 효과를 줄여 점이 튀지 않게 한다.
  const float relief = kNormalScale * std::fmin(1.0f, 2 * z);
  float nx = x + kMoonRelief[at * 2] * relief;
  float ny = y + kMoonRelief[at * 2 + 1] * relief;
  const float len = std::sqrt(nx * nx + ny * ny);
  if (len > 1) { nx /= len; ny /= len; }
  const float nz = std::sqrt(std::fmax(0.0f, 1 - nx * nx - ny * ny));

  // Lommel-Seeliger 반사: 보름에는 가장자리까지 고르게 밝고, 명암 경계에서는 서서히 어두워진다.
  const float sun = std::fmax(0.0f, nx * sx_ + ny * sy_ + nz * sz_);
  // 지형이 과장되어 있으므로 해가 실제로 진 곳은 빠르게 어둡게 한다.
  const float ground = x * sx_ + y * sy_ + z * sz_;
  const float day = std::fmin(1.0f, std::fmax(0.0f, (ground + 0.04f) / 0.08f));
  const float lit = std::fmin(1.0f, 2 * sun / (sun + z + 0.02f)) * day;
  const float light = earthshine_ + (1 - earthshine_) * std::pow(lit, 0.6f);
  return {static_cast<uint8_t>(color[0] * light), static_cast<uint8_t>(color[1] * light),
          static_cast<uint8_t>(color[2] * light)};
}

}  // namespace render
