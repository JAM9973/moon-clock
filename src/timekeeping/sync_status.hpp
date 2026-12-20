// 화면에 달을 보여도 될 만큼 시각을 믿을 수 있는지 판단한다. Arduino에 의존하지 않는다.
#pragma once
#include <cstdint>

namespace timekeeping {

constexpr int64_t kMaxAgeSeconds = 7 * 86400;

class SyncStatus {
 public:
  // uptime: 전원을 켠 뒤 흐른 초. 시각을 다시 맞춰도 바뀌지 않는 값이어야 한다.
  void synced(int64_t uptime) { last_ = uptime; }
  bool everSynced() const { return last_ >= 0; }
  bool trusted(int64_t uptime) const { return last_ >= 0 && uptime - last_ < kMaxAgeSeconds; }

 private:
  int64_t last_ = -1;
};

}  // namespace timekeeping
