// Wi-Fi에 연결하고 NTP로 시스템 시각을 맞춘다. SSID와 비밀번호는 로그에 남기지 않는다.
#pragma once
#include <cstdint>

namespace timekeeping {

void beginNetworkTime(const char* ssid, const char* password);

// loop에서 계속 부른다. 새로 시각을 맞췄으면 true를 한 번 돌려준다.
bool pollNetworkTime();

int64_t uptimeSeconds();

}  // namespace timekeeping
