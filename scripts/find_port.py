"""arduino-cli board list --json 출력에서 Espressif USB 포트 하나를 찾는다."""
import json
import sys

ports = [
    p["port"]["address"]
    for p in json.load(sys.stdin).get("detected_ports", [])
    if p["port"].get("properties", {}).get("vid", "").lower() == "0x303a"
]
if len(ports) != 1:
    sys.exit("Espressif 보드가 1개여야 합니다. 찾은 포트: %s" % (ports or "없음"))
print(ports[0])
