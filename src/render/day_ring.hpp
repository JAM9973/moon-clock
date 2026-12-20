// 달 바깥의 24시간 고리. 정오가 위, 자정이 아래, 시계 방향. 화면 라이브러리에 의존하지 않는다.
#pragma once
#include "moon_image.hpp"

namespace render {

constexpr int kScreenSize = 240;
constexpr int kCenter = 120;  // 달과 고리의 중심 픽셀

// 화면의 (x, y)에 보이는 달의 색. 달 밖은 검은색
Rgb moonOnScreen(const MoonImage& moon, int x, int y);

class DayRing {
 public:
  // 모두 한국 시간으로 그날 0시부터 흐른 초
  DayRing(int rise, int set, int now);

  // 화면의 (x, y)에 고리를 겹친 색
  Rgb over(Rgb base, int x, int y) const;

 private:
  float rise_, set_;  // 정오에서 시계 방향으로 잰 각 (라디안)
  float sunX_, sunY_;
  bool daytime_;
};

}  // namespace render
