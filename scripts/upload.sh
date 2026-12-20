#!/bin/bash
# 고정된 버전인지 확인한 뒤 컴파일하고 업로드한다.
# build/ 안의 파일에는 Wi-Fi 비밀번호가 들어갈 수 있으므로 공유하지 않는다.
set -euo pipefail
cd "$(dirname "$0")/.."

CORE=3.3.13
LGFX=1.3.1
FQBN=esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=4M,PartitionScheme=huge_app,PSRAM=disabled

arduino-cli core list | grep -Eq "^esp32:esp32 +${CORE//./\\.} " || { echo "ESP32 보드 패키지 $CORE 필요"; exit 1; }
arduino-cli lib list | grep -Eq "^LovyanGFX +${LGFX//./\\.} " || { echo "LovyanGFX $LGFX 필요"; exit 1; }

# 컴파일 오류가 Wi-Fi 설정 파일의 내용을 보여주지 않도록 소스 줄 출력을 끄고 관련 줄을 지운다.
if ! arduino-cli compile --fqbn "$FQBN" --build-path build/device \
    --build-property "compiler.cpp.extra_flags=-fno-diagnostics-show-caret" . 2>&1 | sed '/secrets\.h/d'; then
  echo "컴파일 실패. 위에 오류가 안 보이면 Wi-Fi 설정 파일의 따옴표와 형식을 확인하세요."
  exit 1
fi
[ "${1:-}" = "--compile-only" ] && exit 0
PORT=$(arduino-cli board list --json | python3 -I scripts/find_port.py)
echo "포트: $PORT"
arduino-cli upload --fqbn "$FQBN" --port "$PORT" --input-dir build/device .
