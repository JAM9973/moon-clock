// 맥에서 실행하는 일출, 일몰, 24시간 고리 시험
#include <cmath>
#include <cstdio>
#include <vector>

#include "../src/astro/moon.hpp"
#include "../src/astro/sun_times.hpp"
#include "../src/render/day_ring.hpp"

static int failures = 0;
static void check(bool ok, const char* what) {
  printf("%s  %s\n", ok ? "통과" : "실패", what);
  if (!ok) ++failures;
}

static int lum(render::Rgb c) { return c.r + c.g + c.b; }

int main(int argc, char** argv) {
  if (argc != 3) return 2;
  FILE* f = fopen(argv[1], "r");
  if (!f) { puts("기준값 파일 없음"); return 2; }
  char line[200];
  int n = 0; double worstRise = 0, worstSet = 0; bool sameAllDay = true;
  while (fgets(line, sizeof line, f)) {
    if (line[0] == '#') continue;
    int y, mo, d, rh, rm, sh, sm;
    if (sscanf(line, "%d-%d-%d,%d:%d,%d:%d", &y, &mo, &d, &rh, &rm, &sh, &sm) != 7) {
      printf("알 수 없는 줄: %s", line); ++failures; continue;
    }
    const int64_t midnight = astro::unixFromKst(y, mo, d, 0, 0);
    const auto s = astro::sunTimes(midnight, astro::kSeoul);
    const auto late = astro::sunTimes(midnight + 86399, astro::kSeoul);
    sameAllDay = sameAllDay && s.rise == late.rise && s.set == late.set;
    worstRise = std::fmax(worstRise, std::fabs(s.rise - astro::unixFromKst(y, mo, d, rh, rm)) / 60.0);
    worstSet = std::fmax(worstSet, std::fabs(s.set - astro::unixFromKst(y, mo, d, sh, sm)) / 60.0);
    ++n;
  }
  fclose(f);
  printf("천문연구원 비교: 서울 %d일 / 최대 차이 일출 %.1f분, 일몰 %.1f분\n", n, worstRise, worstSet);
  check(n == 122, "3, 6, 9, 12월의 모든 날짜를 비교했다");
  check(worstRise <= 2 && worstSet <= 2, "일출과 일몰이 2분 이내다");
  check(sameAllDay, "하루 중 언제 계산해도 같은 날의 값이 나온다");
  check(astro::secondsOfKstDay(astro::unixFromKst(2026, 12, 21, 0, 0)) == 0 &&
        astro::secondsOfKstDay(astro::unixFromKst(2026, 12, 20, 23, 59)) == 86340, "한국 자정에 날짜가 바뀐다");

  const render::Rgb black{0, 0, 0};
  // 일출 7:30, 일몰 17:30. 해는 15시(오른쪽 위), 22시(아래 오른쪽)
  const render::DayRing day(27000, 63000, 15 * 3600), night(27000, 63000, 22 * 3600);
  const auto at = [&](const render::DayRing& r, double hour) {
    const double a = (hour - 12) * 15 * 3.14159265358979 / 180;
    return lum(r.over(black, 120 + (int)std::lround(112.5 * std::sin(a)), 120 - (int)std::lround(112.5 * std::cos(a))));
  };
  check(at(day, 12) > 3 * at(day, 0) && at(day, 0) > 0, "정오인 위가 밝고 자정인 아래가 어둡다");
  check(at(day, 8) > 3 * at(day, 7) && at(day, 17) > 3 * at(day, 18), "일출과 일몰에서 밝기가 바뀐다");
  check(at(day, 15) == 765, "낮에는 해가 흰색이고 시각에 맞는 자리에 있다");
  check(at(night, 22) > 2 * at(night, 0) && at(night, 22) < 765, "밤에는 해가 회색이다");
  bool clear = true, inside = true;
  for (int h = 0; h < 24; ++h) {
    const render::DayRing r(27000, 63000, h * 3600);
    for (int y = 0; y < render::kScreenSize; ++y)
      for (int x = 0; x < render::kScreenSize; ++x) {
        const double d = std::hypot(x - 120, y - 120);
        const auto c = r.over({9, 9, 9}, x, y), e = r.over(black, x, y);
        if (d <= render::kMoonRadius + 1 && !(c.r == 9 && c.g == 9 && c.b == 9)) clear = false;
        if (d > 119 && lum(e)) inside = false;
      }
  }
  check(clear, "고리와 해가 달을 가리지 않는다");
  check(inside, "고리와 해가 원형 화면 안에 있다");

  // 눈으로 확인할 그림: 동지 15시, 하지 10시, 동지 22시
  const int N = render::kScreenSize;
  const int64_t times[] = {astro::unixFromKst(2026, 12, 21, 15, 0), astro::unixFromKst(2026, 6, 21, 10, 0),
                           astro::unixFromKst(2026, 12, 21, 22, 0)};
  FILE* out = fopen(argv[2], "wb");
  if (!out) return 2;
  std::vector<unsigned char> px(N * N * 3 * 3);
  for (int k = 0; k < 3; ++k) {
    const auto s = astro::sunTimes(times[k], astro::kSeoul);
    const render::DayRing ring(astro::secondsOfKstDay(s.rise), astro::secondsOfKstDay(s.set), astro::secondsOfKstDay(times[k]));
    const render::MoonImage moon(astro::moonState(times[k]));
    for (int y = 0; y < N; ++y)
      for (int x = 0; x < N; ++x) {
        const auto c = ring.over(render::moonOnScreen(moon, x, y), x, y);
        unsigned char* p = &px[(y * N * 3 + k * N + x) * 3];
        p[0] = c.r; p[1] = c.g; p[2] = c.b;
      }
  }
  fprintf(out, "P6\n%d %d\n255\n", N * 3, N);
  fwrite(px.data(), 1, px.size(), out);
  fclose(out);
  printf("%s\n", failures ? "시험 실패" : "모든 시험 통과");
  return failures != 0;
}
