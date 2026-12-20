// 맥에서 실행하는 달 계산과 그림 시험
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../src/astro/moon.hpp"
#include "../src/render/moon_image.hpp"

static int failures = 0;
static void check(bool ok, const char* what) {
  printf("%s  %s\n", ok ? "통과" : "실패", what);
  if (!ok) ++failures;
}

static double lum(const render::Rgb& c) { return (c.r + c.g + c.b) / 765.0; }

static double half(const render::MoonImage& img, int side) {
  double sum = 0; int n = 0;
  const int R = render::kMoonRadius;
  for (int y = -R; y <= R; ++y)
    for (int x = 1; x <= R; ++x)
      if (x * x + y * y < (R - 1) * (R - 1)) { sum += lum(img.pixel(R + side * x, R + y)); ++n; }
  return sum / n;
}

// 위도와 경도(도) 주변의 평균 밝기
static double around(const render::MoonImage& img, double lat, double lon) {
  const double k = 3.14159265358979 / 180; const int R = render::kMoonRadius;
  const int cx = R + (int)std::lround(R * std::cos(lat * k) * std::sin(lon * k));
  const int cy = R - (int)std::lround(R * std::sin(lat * k));
  double sum = 0;
  for (int y = -3; y <= 3; ++y) for (int x = -3; x <= 3; ++x) sum += lum(img.pixel(cx + x, cy + y));
  return sum / 49;
}

int main(int argc, char** argv) {
  if (argc != 3) return 2;
  // Meeus 예제 47.a: 1992-04-12 0시(역학시)
  const auto m = astro::moonPosition((2448724.5 - 2451545.0) / 36525.0);
  printf("예제 47.a: 황경 %.6f 황위 %.6f 거리 %.1f\n", m.lon, m.lat, m.dist);
  check(std::fabs(m.lon - 133.162655) < 0.0005, "달 황경이 Meeus 예제와 같다");
  check(std::fabs(m.lat + 3.229126) < 0.002, "달 황위가 Meeus 예제와 같다");
  check(std::fabs(m.dist - 368409.7) < 5, "달 거리가 Meeus 예제와 같다");

  FILE* f = fopen(argv[1], "r");
  if (!f) { puts("기준값 파일 없음"); return 2; }
  char line[200], name[32];
  int count[4] = {}; double worst = 0, sum = 0; int n = 0;
  const char* names[] = {"합삭", "상현", "망", "하현"};
  while (fgets(line, sizeof line, f)) {
    int y, mo, d, h, mi;
    if (sscanf(line, "%31[^,],%d-%d-%d %d:%d", name, &y, &mo, &d, &h, &mi) != 6) continue;
    int k = -1;
    for (int i = 0; i < 4; ++i) if (!strcmp(name, names[i])) k = i;
    if (k < 0) { printf("알 수 없는 줄: %s", line); ++failures; continue; }
    const int64_t ref = astro::unixFromKst(y, mo, d, h, mi);
    const double diff = (astro::nextPhase(ref - 5 * 86400, k * 90.0) - ref) / 60.0;
    if (std::fabs(diff) > std::fabs(worst)) worst = diff;
    if (std::fabs(diff) > 60) printf("초과: %s %.1f분\n", name, diff);
    sum += std::fabs(diff); ++count[k]; ++n;
  }
  fclose(f);
  printf("천문연구원 비교: 합삭 %d, 상현 %d, 망 %d, 하현 %d건 / 평균 %.1f분, 최대 %.1f분\n",
         count[0], count[1], count[2], count[3], n ? sum / n : 0.0, worst);
  check(count[0] >= 12 && count[1] >= 12 && count[2] >= 12 && count[3] >= 12, "위상마다 기준값이 12건 이상이다");
  check(std::fabs(worst) < 60, "모든 위상 시각이 1시간 이내다");

  const int64_t from = astro::unixFromKst(2026, 12, 8, 0, 0);
  double left[4], right[4];
  for (int k = 0; k < 4; ++k) {
    const auto s = astro::moonState(astro::nextPhase(from, k * 90.0));
    const render::MoonImage img(s);
    left[k] = half(img, -1); right[k] = half(img, 1);
    printf("%s: 밝은 비율 %.3f, 방향 %.1f도, 왼쪽 %.2f 오른쪽 %.2f\n", names[k], s.illuminated, s.limbAngle, left[k], right[k]);
  }
  check(left[0] < 0.1 && right[0] < 0.1, "삭은 양쪽이 어둡다");
  check(right[1] > 4 * left[1], "상현은 오른쪽이 밝다");
  check(left[2] > 0.4 && right[2] > 0.4, "망은 양쪽이 밝다");
  check(left[3] > 4 * right[3], "하현은 왼쪽이 밝다");

  const render::MoonImage full(astro::moonState(astro::nextPhase(from, 180)));
  const double imbrium = around(full, 33, -16), south = around(full, -33, 5);
  const double humorum = around(full, -24, -39), mirrored = around(full, -30, 39);
  printf("비의 바다 %.2f, 남쪽 고지 %.2f / 습기의 바다 %.2f, 반대쪽 고지 %.2f\n", imbrium, south, humorum, mirrored);
  check(imbrium < south - 0.1, "표면의 위아래가 맞다");
  check(humorum < mirrored - 0.1, "표면의 좌우가 맞다");

  // 눈으로 확인할 그림: 12월 9일부터 3.7일 간격 8장
  const int N = render::kMoonSize, K = 8;
  std::vector<unsigned char> px(N * N * K * 3);
  for (int k = 0; k < K; ++k) {
    const render::MoonImage img(astro::moonState(astro::nextPhase(from, 0) + int64_t(k * 3.69 * 86400)));
    for (int y = 0; y < N; ++y)
      for (int x = 0; x < N; ++x) {
        const auto c = img.pixel(x, y);
        unsigned char* p = &px[((y + (k / 4) * N) * N * 4 + (k % 4) * N + x) * 3];
        p[0] = c.r; p[1] = c.g; p[2] = c.b;
      }
  }
  FILE* out = fopen(argv[2], "wb");
  if (!out) return 2;
  fprintf(out, "P6\n%d %d\n255\n", N * 4, N * 2);
  fwrite(px.data(), 1, px.size(), out);
  fclose(out);
  printf("%s\n", failures ? "시험 실패" : "모든 시험 통과");
  return failures != 0;
}
