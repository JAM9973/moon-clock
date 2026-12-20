// 일출과 일몰 계산. Arduino에 의존하지 않는다.
// 출처: Jean Meeus, Astronomical Algorithms 2판, 12장(항성시), 13장(좌표 변환), 15장(출몰)
#pragma once
#include <cstdint>

namespace astro {

struct Place { double lat, lon; };  // 북위, 동경 (도)

constexpr Place kSeoul{37.55, 126.983};  // 도시 중심의 대략적인 좌표

struct SunTimes { int64_t rise, set; };  // 유닉스 시각 (초)

// unixTime이 속한 한국 날짜의 일출과 일몰. 매일 해가 뜨고 지는 위도에서만 쓴다.
SunTimes sunTimes(int64_t unixTime, const Place& place);

// 한국 시간으로 그날 0시부터 흐른 초 (0~86399)
int secondsOfKstDay(int64_t unixTime);

}  // namespace astro
