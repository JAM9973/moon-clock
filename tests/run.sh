#!/bin/bash
# 맥에서 계산 코드를 시험한다.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/host
clang++ -std=c++17 -O2 -Wall -Wextra -o build/host/test_moon tests/test_moon.cpp src/astro/moon.cpp src/render/moon_image.cpp src/render/moon_texture.cpp
build/host/test_moon tests/data/kasi_phases.csv build/host/moon.ppm
clang++ -std=c++17 -O2 -Wall -Wextra -o build/host/test_sync tests/test_sync.cpp
build/host/test_sync
clang++ -std=c++17 -O2 -Wall -Wextra -o build/host/test_sun tests/test_sun.cpp src/astro/moon.cpp src/astro/sun_times.cpp src/render/day_ring.cpp src/render/moon_image.cpp src/render/moon_texture.cpp
build/host/test_sun tests/data/kasi_sun_seoul.csv "${RING_PREVIEW:-build/host/ring.ppm}"
