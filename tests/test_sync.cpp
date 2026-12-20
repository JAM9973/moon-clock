// 맥에서 실행하는 시각 신뢰 판단 시험
#include <cstdio>

#include "../src/timekeeping/sync_status.hpp"

static int failures = 0;
static void check(bool ok, const char* what) {
  printf("%s  %s\n", ok ? "통과" : "실패", what);
  if (!ok) ++failures;
}

int main() {
  constexpr int64_t week = 7 * 86400;
  timekeeping::SyncStatus s;
  check(!s.trusted(0) && !s.trusted(week * 10), "한 번도 못 맞췄으면 믿지 않는다");
  s.synced(0);
  check(s.trusted(0), "켜자마자 맞춰도 인정한다");
  s.synced(100);
  check(s.trusted(100 + 3600), "잠깐 끊긴 동안에는 계속 보여준다");
  check(s.trusted(100 + week - 1), "7일 직전까지는 보여준다");
  check(!s.trusted(100 + week), "7일이 지나면 믿지 않는다");
  s.synced(200 + week);
  check(s.trusted(201 + week), "다시 맞추면 달로 돌아온다");
  return failures != 0;
}
