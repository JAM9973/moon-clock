# moon-clock

작은 원형 화면에 **오늘의 달**을 보여주는 데스크 소품입니다.

| 1. 오늘의 달 | 2. 24시간 고리 추가 |
|---|---|
| <img src="assets/photo.jpg" width="380" alt="원형 화면에 오늘의 달이 표시된 모습"> | <img src="assets/photo-ring.jpg" width="380" alt="달 둘레에 은색 24시간 고리가 표시된 모습"> |

USB 전원에 꽂으면 Wi-Fi로 현재 시각을 맞추고, 지금의 달 모양을 직접 계산해 1분마다 다시 그립니다.

달 둘레의 고리는 24시간 시계입니다. 위가 정오, 아래가 자정이고 시계 방향으로 돕니다. 밝은 선은 낮, 어두운 선은 밤, 점은 지금 해의 위치입니다. 일출과 일몰은 서울 기준이며, 다른 지역은 `src/astro/sun_times.hpp`의 좌표를 바꾸면 됩니다.

## 준비물

- ESP32-S3 Super Mini (플래시 4MB)
- GC9A01 원형 화면 (240×240)
- 2.4GHz Wi-Fi

## 배선

| 화면 | ESP32-S3 |
|---|---|
| SCL (SCLK) | GPIO 4 |
| SDA (MOSI) | GPIO 6 |
| DC | GPIO 5 |
| CS | GPIO 7 |
| RST | GPIO 9 |
| BL | GPIO 2 |

전원(VCC, GND)은 사용하는 화면 모듈의 설명을 따르세요.

## 설치

macOS에서 아래 버전으로 확인했습니다.

- arduino-cli 1.6.1
- esp32 보드 패키지 3.3.13
- LovyanGFX 1.3.1

1. Wi-Fi 설정 파일을 만들고 이름과 비밀번호를 넣습니다.

   ```
   cp -n secrets.example.h secrets.h
   nano secrets.h
   ```

2. 보드를 USB로 연결하고 업로드합니다.

   ```
   ./scripts/upload.sh
   ```

`secrets.h`와 `build/`에는 Wi-Fi 비밀번호가 들어 있으니 공유하지 마세요. 둘 다 git에서 제외되어 있습니다.

## 시험

```
./tests/run.sh
```

보드 없이 계산을 시험합니다. 합삭, 상현, 망, 하현 시각은 한국천문연구원 값과 최대 1.9분, 서울의 일출과 일몰은 최대 0.5분 차이입니다.

## 현재 상태

- [x] 오늘의 달 표시
- [x] Wi-Fi로 시각 맞추기
- [x] 일출과 일몰을 보여주는 24시간 고리

시각을 한 번도 맞추지 못했거나 마지막으로 맞춘 지 7일이 지나면 "시간 확인 필요"가 표시됩니다.

## 자료 출처

- 달 이미지와 고도 자료: NASA's Scientific Visualization Studio, CGI Moon Kit
- 달 위상 시각 비교값: [한국천문연구원 월별 천문현상](https://astro.kasi.re.kr/kor/life/pageView/7)
- 일출과 일몰 비교값: [한국천문연구원 월별 해/달 출몰시각](https://astro.kasi.re.kr/life/pageView/6)
