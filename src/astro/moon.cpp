#include "moon.hpp"

#include <cmath>

namespace astro {
namespace {

constexpr double kRad = 3.14159265358979323846 / 180.0;
constexpr double kAuKm = 149597870.7;
constexpr double kDeltaT = 69.2;  // 역학시 - 세계시 (초). 2020년대 값으로, 몇 초 틀려도 영향이 없다

double wrap360(double d) {
  d = std::fmod(d, 360.0);
  return d < 0 ? d + 360.0 : d;
}
double wrap180(double d) {
  d = wrap360(d);
  return d > 180.0 ? d - 360.0 : d;
}

struct LonDistTerm { int8_t d, m, mp, f; int32_t l, r; };
struct LatTerm { int8_t d, m, mp, f; int32_t b; };

// Meeus 표 47.A (경도 1e-6도, 거리 1e-3km)
const LonDistTerm kLonDist[] = {
    {0, 0, 1, 0, 6288774, -20905355}, {2, 0, -1, 0, 1274027, -3699111},
    {2, 0, 0, 0, 658314, -2955968},   {0, 0, 2, 0, 213618, -569925},
    {0, 1, 0, 0, -185116, 48888},     {0, 0, 0, 2, -114332, -3149},
    {2, 0, -2, 0, 58793, 246158},     {2, -1, -1, 0, 57066, -152138},
    {2, 0, 1, 0, 53322, -170733},     {2, -1, 0, 0, 45758, -204586},
    {0, 1, -1, 0, -40923, -129620},   {1, 0, 0, 0, -34720, 108743},
    {0, 1, 1, 0, -30383, 104755},     {2, 0, 0, -2, 15327, 10321},
    {0, 0, 1, 2, -12528, 0},          {0, 0, 1, -2, 10980, 79661},
    {4, 0, -1, 0, 10675, -34782},     {0, 0, 3, 0, 10034, -23210},
    {4, 0, -2, 0, 8548, -21636},      {2, 1, -1, 0, -7888, 24208},
    {2, 1, 0, 0, -6766, 30824},       {1, 0, -1, 0, -5163, -8379},
    {1, 1, 0, 0, 4987, -16675},       {2, -1, 1, 0, 4036, -12831},
    {2, 0, 2, 0, 3994, -10445},       {4, 0, 0, 0, 3861, -11650},
    {2, 0, -3, 0, 3665, 14403},       {0, 1, -2, 0, -2689, -7003},
    {2, 0, -1, 2, -2602, 0},          {2, -1, -2, 0, 2390, 10056},
    {1, 0, 1, 0, -2348, 6322},        {2, -2, 0, 0, 2236, -9884},
    {0, 1, 2, 0, -2120, 5751},        {0, 2, 0, 0, -2069, 0},
    {2, -2, -1, 0, 2048, -4950},      {2, 0, 1, -2, -1773, 4130},
    {2, 0, 0, 2, -1595, 0},           {4, -1, -1, 0, 1215, -3958},
    {0, 0, 2, 2, -1110, 0},           {3, 0, -1, 0, -892, 3258},
    {2, 1, 1, 0, -810, 2616},         {4, -1, -2, 0, 759, -1897},
    {0, 2, -1, 0, -713, -2117},       {2, 2, -1, 0, -700, 2354},
    {2, 1, -2, 0, 691, 0},            {2, -1, 0, -2, 596, 0},
    {4, 0, 1, 0, 549, -1423},         {0, 0, 4, 0, 537, -1117},
    {4, -1, 0, 0, 520, -1571},        {1, 0, -2, 0, -487, -1739},
    {2, 1, 0, -2, -399, 0},           {0, 0, 2, -2, -381, -4421},
    {1, 1, 1, 0, 351, 0},             {3, 0, -2, 0, -340, 0},
    {4, 0, -3, 0, 330, 0},            {2, -1, 2, 0, 327, 0},
    {0, 2, 1, 0, -323, 1165},         {1, 1, -1, 0, 299, 0},
    {2, 0, 3, 0, 294, 0},             {2, 0, -1, -2, 0, 8752},
};

// Meeus 표 47.B 중 큰 항 (1e-6도)
const LatTerm kLat[] = {
    {0, 0, 0, 1, 5128122},  {0, 0, 1, 1, 280602},   {0, 0, 1, -1, 277693},
    {2, 0, 0, -1, 173237},  {2, 0, -1, 1, 55413},   {2, 0, -1, -1, 46271},
    {2, 0, 0, 1, 32573},    {0, 0, 2, 1, 17198},    {2, 0, 1, -1, 9266},
    {0, 0, 2, -1, 8822},    {2, -1, 0, -1, 8216},   {2, 0, -2, -1, 4324},
    {2, 0, 1, 1, 4200},     {2, 1, 0, -1, -3359},   {2, -1, -1, 1, 2463},
    {2, -1, 0, 1, 2211},    {2, -1, -1, -1, 2065},  {0, 1, -1, -1, -1870},
    {4, 0, -1, -1, 1828},   {0, 1, 0, 1, -1794},    {0, 0, 0, 3, -1749},
    {0, 1, -1, 1, -1565},   {1, 0, 0, 1, -1491},    {0, 1, 1, 1, -1475},
    {0, 1, 1, -1, -1410},   {0, 1, 0, -1, -1344},   {1, 0, 0, -1, -1335},
    {0, 0, 3, 1, 1107},     {4, 0, 0, -1, 1021},    {4, 0, -1, 1, 833},
};

double centuriesFromUnix(double unixTime) {
  return ((unixTime + kDeltaT) / 86400.0 + 2440587.5 - 2451545.0) / 36525.0;
}

double elongationAt(double unixTime) {
  const double t = centuriesFromUnix(unixTime);
  return wrap360(moonPosition(t).lon - sunPosition(t).lon);
}

}  // namespace

int64_t unixFromKst(int y, int m, int d, int hour, int minute) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const int64_t yoe = y - era * 400;
  const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const int64_t days = era * 146097 + doe - 719468;
  return days * 86400 + hour * 3600 + minute * 60 - kKstOffset;
}

// 두 천체에 똑같이 더해지는 장동은 빼고, 해의 광행차만 반영한다.
Ecliptic sunPosition(double t) {
  const double l0 = 280.46646 + t * (36000.76983 + t * 0.0003032);
  const double m = (357.52911 + t * (35999.05029 - t * 0.0001537)) * kRad;
  const double e = 0.016708634 - t * (0.000042037 + t * 0.0000001267);
  const double c = (1.914602 - t * (0.004817 + t * 0.000014)) * std::sin(m) +
                   (0.019993 - t * 0.000101) * std::sin(2 * m) +
                   0.000289 * std::sin(3 * m);
  const double r = 1.000001018 * (1 - e * e) / (1 + e * std::cos(m + c * kRad));
  return {wrap360(l0 + c - 0.00569), 0.0, r * kAuKm};
}

Ecliptic moonPosition(double t) {
  const double lp = wrap360(218.3164477 + t * (481267.88123421 + t * (-0.0015786 + t / 538841.0))) * kRad;
  const double d = wrap360(297.8501921 + t * (445267.1114034 + t * (-0.0018819 + t / 545868.0))) * kRad;
  const double m = wrap360(357.5291092 + t * (35999.0502909 - t * 0.0001536)) * kRad;
  const double mp = wrap360(134.9633964 + t * (477198.8675055 + t * (0.0087414 + t / 69699.0))) * kRad;
  const double f = wrap360(93.2720950 + t * (483202.0175233 - t * 0.0036539)) * kRad;
  const double e = 1 - t * (0.002516 + t * 0.0000074);
  const double a1 = wrap360(119.75 + 131.849 * t) * kRad;
  const double a2 = wrap360(53.09 + 479264.290 * t) * kRad;
  const double a3 = wrap360(313.45 + 481266.484 * t) * kRad;
  const double ePow[] = {1.0, e, e * e};

  double sl = 0, sr = 0, sb = 0;
  for (const auto& k : kLonDist) {
    const double arg = k.d * d + k.m * m + k.mp * mp + k.f * f;
    const double w = ePow[k.m < 0 ? -k.m : k.m];
    sl += k.l * w * std::sin(arg);
    sr += k.r * w * std::cos(arg);
  }
  for (const auto& k : kLat) {
    const double arg = k.d * d + k.m * m + k.mp * mp + k.f * f;
    sb += k.b * ePow[k.m < 0 ? -k.m : k.m] * std::sin(arg);
  }
  sl += 3958 * std::sin(a1) + 1962 * std::sin(lp - f) + 318 * std::sin(a2);
  sb += -2235 * std::sin(lp) + 382 * std::sin(a3) + 175 * std::sin(a1 - f) +
        175 * std::sin(a1 + f) + 127 * std::sin(lp - mp) - 115 * std::sin(lp + mp);
  return {wrap360(lp / kRad + sl * 1e-6), sb * 1e-6, 385000.56 + sr * 1e-3};
}

MoonState moonState(int64_t unixTime) {
  const double t = centuriesFromUnix(static_cast<double>(unixTime));
  const Ecliptic sun = sunPosition(t);
  const Ecliptic moon = moonPosition(t);
  const double dLon = (sun.lon - moon.lon) * kRad;
  const double lat = moon.lat * kRad;
  const double psi = std::acos(std::cos(lat) * std::cos(dLon));
  const double i = std::atan2(sun.dist * std::sin(psi), moon.dist - sun.dist * std::cos(psi));
  MoonState s;
  s.elongation = wrap360(moon.lon - sun.lon);
  s.phaseAngle = i / kRad;
  s.illuminated = (1 + std::cos(i)) / 2;
  s.limbAngle = wrap360(std::atan2(std::sin(dLon), -std::sin(lat) * std::cos(dLon)) / kRad);
  return s;
}

int64_t nextPhase(int64_t from, double target) {
  constexpr double kRate = 360.0 / (29.530588 * 86400.0);  // 첫 추정에만 쓰는 평균 속도
  double t = from + wrap360(target - elongationAt(static_cast<double>(from))) / kRate;
  for (int n = 0; n < 12; ++n) {
    const double step = wrap180(target - elongationAt(t)) / kRate;
    t += step;
    if (std::fabs(step) < 0.5) break;
  }
  return static_cast<int64_t>(std::llround(t));
}

}  // namespace astro
