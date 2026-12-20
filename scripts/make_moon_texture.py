"""NASA 달 지도를 화면 크기의 앞면 그림으로 바꿔 src/render/moon_texture.*를 만든다.

사용법: python3 -I scripts/make_moon_texture.py   (macOS 기본 기능만 사용)
"""
import math
import os
import struct
import subprocess
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RADIUS = 100  # 화면에서 달의 반지름 (픽셀)
SIZE = 2 * RADIUS + 1
SS = 4  # 한 픽셀을 가로세로 4번씩 나눠 평균한다
MOON_KM = 1737.4
DEM_KM_PER_STEP = 20.0 / 255  # 8비트 고도 지도의 대략적인 한 단계. 정밀한 값은 필요 없다
RELIEF = 3.2  # 작은 화면에서 충돌구가 보이도록 경사를 과장하는 배수
CHROMA = 0.6  # 대비를 넓힐 때 함께 커지는 색을 눈에 보이는 달에 가깝게 줄인다
NORMAL_SCALE = 0.5  # int8 127이 나타내는 법선 변화량


def load(name):
    with tempfile.TemporaryDirectory() as d:
        out = os.path.join(d, "a.bmp")
        subprocess.run(["sips", "-s", "format", "bmp", os.path.join(ROOT, "assets/nasa", name), "--out", out],
                       check=True, stdout=subprocess.DEVNULL)
        b = open(out, "rb").read()
    offset, = struct.unpack_from("<I", b, 10)
    w, h = struct.unpack_from("<ii", b, 18)
    bpp, = struct.unpack_from("<H", b, 28)
    assert bpp in (24, 32), bpp
    n = bpp // 8
    stride = (w * n + 3) // 4 * 4

    def get(x, y):  # y는 북쪽이 0
        line = h - 1 - y if h > 0 else y
        p = offset + line * stride + x * n
        return b[p + 2], b[p + 1], b[p]
    return w, abs(h), get


def sampler(image, channel=None):
    """경도와 위도(라디안)로 값을 부드럽게 읽는다. 지도 가운데가 경도 0도다."""
    w, h, get = image

    def at(lon, lat):
        fx = (lon / (2 * math.pi) + 0.5) * w - 0.5
        fy = (0.5 - lat / math.pi) * h - 0.5
        x0, y0 = math.floor(fx), math.floor(fy)
        tx, ty = fx - x0, fy - y0
        ya, yb = max(0, min(h - 1, y0)), max(0, min(h - 1, y0 + 1))
        p = [get(x0 % w, ya), get((x0 + 1) % w, ya), get(x0 % w, yb), get((x0 + 1) % w, yb)]
        k = [(1 - tx) * (1 - ty), tx * (1 - ty), (1 - tx) * ty, tx * ty]
        if channel is not None:
            return sum(a * q[channel] for a, q in zip(k, p))
        return [sum(a * q[c] for a, q in zip(k, p)) for c in range(3)]
    return at


color_at = sampler(load("lroc_color_2k.jpg"))
height_at = sampler(load("ldem_3_8bit.jpg"), 0)
STEP = math.radians(0.45)

rgb, normal = [], []
for row in range(SIZE):
    for col in range(SIZE):
        c, dn, hit = [0.0] * 3, [0.0] * 2, 0
        for sy in range(SS):
            for sx in range(SS):
                x = (col - RADIUS + (sx + 0.5) / SS - 0.5) / RADIUS
                y = -(row - RADIUS + (sy + 0.5) / SS - 0.5) / RADIUS
                r2 = x * x + y * y
                if r2 >= 1:
                    continue
                z = math.sqrt(1 - r2)
                lat, lon = math.asin(y), math.atan2(x, z)
                for i, v in enumerate(color_at(lon, lat)):
                    c[i] += v
                hit += 1
                if sx % 2 == 0 and sy % 2 == 0:
                    cl = max(0.15, math.cos(lat))
                    k = RELIEF * DEM_KM_PER_STEP / (2 * STEP * MOON_KM)
                    ge = (height_at(lon + STEP, lat) - height_at(lon - STEP, lat)) * k / cl
                    gn = (height_at(lon, min(1.57, lat + STEP)) - height_at(lon, max(-1.57, lat - STEP))) * k
                    nx = x - ge * math.cos(lon) + gn * math.sin(lat) * math.sin(lon)
                    ny = y - gn * math.cos(lat)
                    nz = z + ge * math.sin(lon) + gn * math.sin(lat) * math.cos(lon)
                    q = math.sqrt(nx * nx + ny * ny + nz * nz)
                    dn[0] += nx / q - x
                    dn[1] += ny / q - y
        rgb.append(([v / (SS * SS) for v in c], hit))
        m = max(1, hit / 4)
        normal.append([max(-127, min(127, round(v / m / NORMAL_SCALE * 127))) for v in dn])

# 앞면의 밝기 분포에 맞춰 대비를 넓힌다.
lum = sorted(sum(v) / 3 for v, hit in rgb if hit == SS * SS)
lo, hi = lum[int(len(lum) * 0.005)], lum[int(len(lum) * 0.997)]
print("밝기 범위 %.0f~%.0f" % (lo, hi))
gain, base = (250 - 58) / (hi - lo), 58
flat = []
for v, hit in rgb:
    cover = hit / (SS * SS)
    gray = sum(v) / 3
    for a in (gray + (c - gray) * CHROMA for c in v):
        full = a / cover if hit else 0
        flat.append(max(0, min(255, round((base + (full - lo) * gain) * cover))) if hit else 0)
bumps = [v for pair in normal for v in pair]


def rows(values):
    return "\n".join("    " + ",".join(map(str, values[i:i + 32])) + "," for i in range(0, len(values), 32))


note = "// scripts/make_moon_texture.py가 만든 파일. 직접 고치지 않는다.\n// 자료: NASA's Scientific Visualization Studio, CGI Moon Kit (LROC, LOLA)\n"
with open(os.path.join(ROOT, "src/render/moon_texture.hpp"), "w", encoding="utf-8") as f:
    f.write(note + "#pragma once\n#include <cstdint>\n\nnamespace render {\n\n"
            "constexpr int kMoonRadius = %d;\nconstexpr int kMoonSize = 2 * kMoonRadius + 1;\n"
            "constexpr float kNormalScale = %sf / 127;\n\n"
            "extern const uint8_t kMoonColor[kMoonSize * kMoonSize * 3];  // R, G, B\n"
            "extern const int8_t kMoonRelief[kMoonSize * kMoonSize * 2];  // 법선의 x, y 변화량\n\n"
            "}  // namespace render\n" % (RADIUS, NORMAL_SCALE))
with open(os.path.join(ROOT, "src/render/moon_texture.cpp"), "w", encoding="utf-8") as f:
    f.write(note + '#include "moon_texture.hpp"\n\nnamespace render {\n\n'
            "const uint8_t kMoonColor[kMoonSize * kMoonSize * 3] = {\n" + rows(flat) + "\n};\n\n"
            "const int8_t kMoonRelief[kMoonSize * kMoonSize * 2] = {\n" + rows(bumps) + "\n};\n\n}  // namespace render\n")
