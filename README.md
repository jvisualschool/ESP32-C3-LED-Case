# 19. ESP32-C3 Dynamic Weather & Animation Showcase

<p align="center">
  <img src="screenshot_webp/screenshot1.webp" width="400" />
  <img src="screenshot_webp/screenshot2.webp" width="400" />
</p>

이 프로젝트는 ESP32-C3와 MAX7219 도트 매트릭스(8x32)를 결합하여 실시간 날씨, 시간, 그리고 화려한 애니메이션을 보여주는 스마트 디스플레이입니다.

## 1. 하드웨어 사양
- **보드**: ESP32-C3 (SuperMini 등)
- **디스플레이**: MAX7219 8x32 도트 매트릭스 (4개 모듈)
- **OLED**: 내장 SSD1306 (72x40) - 시간/날씨/RSSI 보조 표시
- **전원**: USB-C 보조배터리 (중간 스위치 포함)
- **핀 연결**:
  - **DIN (Data)**: GPIO 7
  - **CLK (Clock)**: GPIO 4 (OLED SCL 충돌 방지)
  - **CS (Chip Select)**: GPIO 10
  - **OLED SDA/SCL**: GPIO 5 / GPIO 6
  - **VCC/GND**: 5V / GND (공통 접지 필수)

## 2. 부팅 시퀀스
1. **도트 성장 애니메이션**: 1x1 → 2x2 → 3x3 → 4x4 점이 화면을 좌우로 가로지르기
2. **카운트다운**: 100→97 (1초 간격) → 96→6 (초고속) → 5→1 (1초 간격) → GO!
3. **ESP32 로고**: 어둡게 1초 → 서서히 밝아짐 → 밝게 1초
4. **WiFi 연결**: "WiFi..." 문구가 느리게 깜빡이며 연결 대기
5. **NTP 시간 동기화** + **날씨 데이터 가져오기**

## 3. 메인 루프 (무한 반복)
### 텍스트 애니메이션 효과 6종
각 효과의 이름이 직접 표시됩니다:

| # | 효과명 | 설명 |
|---|--------|------|
| 1 | FADE | 서서히 나타났다 사라짐 |
| 2 | BLINDS | 블라인드처럼 한 줄씩 등장 |
| 3 | GROW UP | 아래에서 위로 자라남 |
| 4 | DOWN | 위에서 아래로 스크롤 |
| 5 | SCAN | 수평 스캔 라인 |
| 6 | CURSOR | 중앙에서 커서가 열리며 등장 |

### 그래픽 애니메이션 16종

| # | 이름 | 설명 |
|---|------|------|
| 0 | Line Scan | 세로줄이 왼→오로 스캔 |
| 1 | Sine Wave | 사인파 웨이브 |
| 2 | Bounce Ball | 대각선으로 튕기는 공 |
| 3 | Center Expand | 중앙에서 양쪽으로 확장 |
| 4 | Cross Sweep | 양쪽에서 교차하며 지나감 |
| 5 | Matrix Rain | 매트릭스 스타일 비 내리기 |
| 6 | Snowstorm | 눈보라 (랜덤 눈송이) |
| 7 | Explosion | 중앙에서 폭발 후 수축 |
| 8 | Heartbeat | 심장박동 가로줄 펄스 |
| 9 | Tornado | 세로 토네이도 회전 |
| 10 | Sparks | 중앙에서 퍼지는 불꽃 |
| 11 | Checkerboard | 체크무늬 깜빡임 |
| 12 | Fire | 아래에서 타오르는 불꽃 |
| 13 | DNA Helix | 이중 나선 회전 |
| 14 | Shutter | 위아래에서 닫히고 열리기 |
| 15 | Equalizer | 오디오 이퀄라이저 바 |

### 날씨 정보 스크롤
- 날짜, 시간, 온도, 습도, 날씨 상태, WiFi RSSI가 우→좌로 스크롤

## 4. 웹 프리뷰 (preview.html)
`preview.html`을 브라우저에서 열면 실제 기기 없이도 모든 애니메이션을 시뮬레이션할 수 있습니다.
- 실제 LED와 동일한 **5x8 비트맵 폰트** 사용 (세로 8도트 전체 활용)
- **원형 LED** 발광 효과로 실제 매트릭스와 유사한 시각적 경험
- 부팅 시퀀스, 텍스트 효과 6종, 그래픽 애니메이션 16종 모두 재현

## 5. 필요 라이브러리
- **MD_Parola**
- **MD_MAX72XX**
- **ArduinoJson**
- **Adafruit_SSD1306** + **Adafruit_GFX**
- **WiFi**, **HTTPClient** (ESP32 기본 포함)

## 6. 설치 및 실행
1. `secrets.h.example`을 복사하여 `secrets.h`를 생성합니다.
2. `secrets.h`에 본인의 Wi-Fi SSID, 비밀번호, OpenWeatherMap API 키를 입력합니다.
3. `19_Matrix_CharacterTest_C3.ino` 파일을 엽니다.
4. 보드 설정을 **ESP32C3 Dev Module**로 선택합니다.
5. 업로드 후 연출을 즐기세요!

> **참고**: `secrets.h`는 `.gitignore`에 등록되어 있어 GitHub에 업로드되지 않습니다.

## 7. 보조배터리 사용 팁
- USB-C 보조배터리의 **전원 버튼을 먼저 누른 후** 스위치를 켜야 합니다.
- 보조배터리가 절전 모드에 들어가면 전원 버튼을 눌러 깨워야 합니다.
- 일부 보조배터리는 **더블 클릭**으로 저전류 모드(Always-on)를 지원합니다.
