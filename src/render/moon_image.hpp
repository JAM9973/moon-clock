// 달 원반의 픽셀 색을 구한다. 화면 라이브러리에 의존하지 않는다.
#pragma once
#include <cstdint>

#include "../astro/moon.hpp"
#include "moon_texture.hpp"

namespace render {

struct Rgb { uint8_t r, g, b; };

class MoonImage {
 public:
  explicit MoonImage(const astro::MoonState& state);

  // 왼쪽 위가 (0, 0)이고 한 변이 kMoonSize다. 원반 밖은 검은색.
  Rgb pixel(int col, int row) const;

 private:
  float sx_, sy_, sz_;  // 달에서 본 해의 방향
  float earthshine_;
};

}  // namespace render
