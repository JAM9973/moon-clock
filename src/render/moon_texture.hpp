// scripts/make_moon_texture.py가 만든 파일. 직접 고치지 않는다.
// 자료: NASA's Scientific Visualization Studio, CGI Moon Kit (LROC, LOLA)
#pragma once
#include <cstdint>

namespace render {

constexpr int kMoonRadius = 100;
constexpr int kMoonSize = 2 * kMoonRadius + 1;
constexpr float kNormalScale = 0.5f / 127;

extern const uint8_t kMoonColor[kMoonSize * kMoonSize * 3];  // R, G, B
extern const int8_t kMoonRelief[kMoonSize * kMoonSize * 2];  // 법선의 x, y 변화량

}  // namespace render
