// 달과 해의 위치 계산. Arduino에 의존하지 않아 맥에서도 시험할 수 있다.
// 출처: Jean Meeus, Astronomical Algorithms 2판, 25장(해), 47장(달), 48장(달의 밝은 부분)
#pragma once
#include <cstdint>

namespace astro {

struct Ecliptic {
  double lon;   // 황경 (도)
  double lat;   // 황위 (도)
  double dist;  // 거리 (km)
};

struct MoonState {
  double elongation;   // 달 황경 - 해 황경, 0~360도. 0 삭, 90 상현, 180 망, 270 하현
  double phaseAngle;   // 위상각 (도). 0이면 보름, 180이면 삭
  double illuminated;  // 밝은 부분의 비율 0~1
  double limbAngle;    // 밝은 쪽의 방향 (도). 황도 북쪽에서 왼쪽으로 잰 각. 270이면 오른쪽
};

constexpr int kKstOffset = 9 * 3600;

int64_t unixFromKst(int year, int month, int day, int hour, int minute);

// centuries: J2000.0부터 잰 율리우스 세기 (역학시)
Ecliptic sunPosition(double centuries);
Ecliptic moonPosition(double centuries);

MoonState moonState(int64_t unixTime);

// from 이후 처음으로 elongation이 target(도)이 되는 시각
int64_t nextPhase(int64_t from, double target);

}  // namespace astro
