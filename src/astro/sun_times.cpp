#include "sun_times.hpp"

#include <cmath>

#include "moon.hpp"

namespace astro {
namespace {

constexpr double kRad = 3.14159265358979323846 / 180.0;
constexpr double kHorizon = -0.8333;  // 해의 위쪽 끝이 지평선에 닿을 때 중심의 고도. 대기 굴절 포함

struct Equatorial { double ra, dec; };  // 적경, 적위 (도)

Equatorial sunEquatorial(double unixTime) {
  const double t = (unixTime / 86400.0 + 2440587.5 - 2451545.0) / 36525.0;
  const double lon = sunPosition(t).lon * kRad;
  const double tilt = (23.439291 - 0.0130042 * t) * kRad;
  return {std::atan2(std::cos(tilt) * std::sin(lon), std::cos(lon)) / kRad,
          std::asin(std::sin(tilt) * std::sin(lon)) / kRad};
}

// 해의 시간각 (도, -180~180). 남중이면 0, 서쪽이 양수
double hourAngle(double unixTime, const Place& place) {
  const double days = unixTime / 86400.0 + 2440587.5 - 2451545.0;
  const double sidereal = 280.46061837 + 360.98564736629 * days;
  return std::remainder(sidereal + place.lon - sunEquatorial(unixTime).ra, 360.0);
}

// 해가 지평선에 있을 때 시간각의 크기 (도)
double horizonAngle(double unixTime, const Place& place) {
  const double dec = sunEquatorial(unixTime).dec * kRad, lat = place.lat * kRad;
  return std::acos((std::sin(kHorizon * kRad) - std::sin(lat) * std::sin(dec)) / (std::cos(lat) * std::cos(dec))) / kRad;
}

}  // namespace

int secondsOfKstDay(int64_t unixTime) {
  const int64_t s = (unixTime + kKstOffset) % 86400;
  return static_cast<int>(s < 0 ? s + 86400 : s);
}

SunTimes sunTimes(int64_t unixTime, const Place& place) {
  const double noon = static_cast<double>(unixTime - secondsOfKstDay(unixTime) + 43200);
  // side가 -1이면 일출, 1이면 일몰. 해가 1도 움직이는 데 240초가 걸린다.
  const auto solve = [&](int side) {
    double t = noon + side * 6 * 3600;
    for (int n = 0; n < 5; ++n) t += (side * horizonAngle(t, place) - hourAngle(t, place)) * 240.0;
    return static_cast<int64_t>(std::llround(t));
  };
  return {solve(-1), solve(1)};
}

}  // namespace astro
