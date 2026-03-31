#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include "secrets.h"

// --- Matrix & OLED Configuration ---
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define DATA_PIN  7
#define CLK_PIN   4  // 6번 핀이 OLED SCL과 충돌하여 4번으로 변경 (배선 수정 필요)
#define CS_PIN    10 // CS는 그대로 10번 사용

// OLED (72x40 for ESP32-C3 integrated)
#define OLED_SDA 5
#define OLED_SCL 6
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_X_OFFSET 28
#define OLED_Y_OFFSET 12

const String weather_url = String("http://api.openweathermap.org/data/2.5/weather?q=Seoul&appid=") + weather_api_key + "&units=metric&lang=en";

MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// 최종 텍스트 애니메이션 목록 (확인 완료)
textEffect_t textEffects[] = {
  PA_FADE, PA_BLINDS, PA_GROW_UP, PA_SCROLL_DOWN, PA_SCAN_HORIZ, PA_OPENING_CURSOR
};
const char* effectNames[] = {
  "FADE", "BLINDS", "GROW UP", "DOWN", "SCAN", "CURSOR"
};
const int totalTextEffects = sizeof(textEffects) / sizeof(textEffects[0]);

const int slowDelay = 80;
const int fastDelay = 15;
const int weatherDelay = 33; // 25ms에서 30% 느려짐 (약 33ms)

enum State { STATE_WEATHER, STATE_TEXT_ANIM, STATE_GRAPHIC_ANIM };
State currentState = STATE_WEATHER;
int currentTextIdx = 0;
int currentGraphicIdx = 0;

String weatherMessage = "Connecting...";
String weatherSummary = "";
String weatherDataStr = "";
unsigned long lastWeatherUpdate = 0;
const long updateInterval = 600000;

void updateOLED() {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    oled.setCursor(OLED_X_OFFSET, OLED_Y_OFFSET + 0);
    oled.printf("%02d:%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
  }
  oled.setCursor(OLED_X_OFFSET, OLED_Y_OFFSET + 12);
  oled.print("Seoul: " + weatherSummary);
  oled.setCursor(OLED_X_OFFSET, OLED_Y_OFFSET + 24);
  oled.print("RSSI: " + String(WiFi.RSSI()));
  oled.display();
}

void updateWeatherMessage() {
  struct tm timeinfo;
  String timeStr = "";
  if (getLocalTime(&timeinfo)) {
    char buf[30];
    strftime(buf, sizeof(buf), "%m-%d %H:%M", &timeinfo);
    timeStr = String(buf);
  }
  weatherMessage = " " + timeStr + " " + weatherDataStr + " WiFi:" + String(WiFi.RSSI()) + "dBm ";
}

void fetchWeather() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(weather_url);
    if (http.GET() > 0) {
      String payload = http.getString();
      DynamicJsonDocument doc(1024);
      deserializeJson(doc, payload);
      float temp = doc["main"]["temp"];
      weatherSummary = String(temp, 1) + "C";
      weatherDataStr = "Temp:" + String(temp, 1) + "C Hum:" + String((int)doc["main"]["humidity"]) + "% " + (const char*)doc["weather"][0]["description"];
      updateWeatherMessage();
    }
    http.end();
  }
}

void runGraphicAnim(int index) {
  MD_MAX72XX *mx = P.getGraphicObject();
  switch(index) {
    // --- 기존 5종 ---
    case 0: // 라인 스캔 (왼→오)
      for (int i=0; i<32; i++) { mx->setColumn(i, 0xFF); mx->update(); delay(15); mx->clear(); } break;
    case 1: // 사인파
      for (int t=0; t<40; t++) { mx->clear(); for (int x=0; x<32; x++) { int y = 4 + 3*sin((x+t)*0.4); mx->setPoint(y, x, true); } mx->update(); delay(30); } break;
    case 2: // 바운스 볼
      { int px=0, py=0, dx=1, dy=1; for (int i=0; i<60; i++) { mx->clear(); mx->setPoint(py, px, true); mx->update(); px+=dx; py+=dy; if(px>=31||px<=0)dx*=-1; if(py>=7||py<=0)dy*=-1; delay(20); } } break;
    case 3: // 중앙 확장
      for (int i=0; i<16; i++) { mx->setColumn(15-i, 0xFF); mx->setColumn(16+i, 0xFF); mx->update(); delay(30); } break;
    case 4: // 양쪽 교차
      for (int i=0; i<32; i++) { mx->setColumn(i, 0xFF); mx->setColumn(31-i, 0xFF); mx->update(); delay(20); mx->clear(); } break;

    // --- 신규 10종 ---
    case 5: // Matrix Rain (매트릭스 비)
      { uint8_t drops[32]; for(int i=0;i<32;i++) drops[i]=random(8);
        for(int t=0;t<60;t++) { mx->clear();
          for(int x=0;x<32;x++) { mx->setPoint(drops[x]%8, x, true); mx->setPoint((drops[x]+1)%8, x, true);
            if(t%2==0) drops[x]++; } mx->update(); delay(40); } } break;

    case 6: // 눈보라 (Snowstorm)
      for(int t=0;t<80;t++) { mx->clear();
        for(int f=0;f<8;f++) { mx->setPoint(random(8), random(32), true); }
        mx->update(); delay(50); } break;

    case 7: // 폭발 (Explosion)
      { for(int r=0;r<5;r++) { mx->clear();
          for(int a=0;a<16;a++) { float ang=a*3.14159/8.0; int px=16+(int)(r*3*cos(ang)); int py=4+(int)(r*1.5*sin(ang));
            if(px>=0&&px<32&&py>=0&&py<8) mx->setPoint(py,px,true); }
          mx->update(); delay(80); }
        for(int r=4;r>=0;r--) { mx->clear();
          for(int a=0;a<16;a++) { float ang=a*3.14159/8.0; int px=16+(int)(r*3*cos(ang)); int py=4+(int)(r*1.5*sin(ang));
            if(px>=0&&px<32&&py>=0&&py<8) mx->setPoint(py,px,true); }
          mx->update(); delay(80);} } break;

    case 8: // 하트비트 (Heartbeat) - 가로줄 펄스
      for(int p=0;p<4;p++) { 
        for(int w=0;w<8;w++) { mx->clear(); mx->setRow(0,3,0xFF>>(7-w)); mx->setRow(0,4,0xFF>>(7-w)); mx->update(); delay(20); }
        for(int w=7;w>=0;w--) { mx->clear(); mx->setRow(0,3,0xFF>>(7-w)); mx->setRow(0,4,0xFF>>(7-w)); mx->update(); delay(20); }
        delay(200); } break;

    case 9: // 토네이도 (Tornado) - 세로 회전
      for(int t=0;t<48;t++) { mx->clear();
        for(int y=0;y<8;y++) { int offset = (int)(3*sin((y+t)*0.8)); mx->setPoint(y, 16+offset, true); mx->setPoint(y, 15+offset, true); }
        mx->update(); delay(40); } break;

    case 10: // 스파크 (Sparks) - 중앙에서 퍼지는 불꽃
      for(int t=0;t<40;t++) { mx->clear();
        for(int s=0;s<6;s++) { int sx=16+random(-t/2,t/2+1); int sy=4+random(-t/4,t/4+1);
          if(sx>=0&&sx<32&&sy>=0&&sy<8) mx->setPoint(sy,sx,true); }
        mx->update(); delay(40); } break;

    case 11: // 체커보드 (Checkerboard) - 깜빡이는 패턴
      for(int t=0;t<8;t++) { mx->clear();
        for(int y=0;y<8;y++) for(int x=0;x<32;x++) 
          if((x+y+t)%2==0) mx->setPoint(y,x,true);
        mx->update(); delay(200); } break;

    case 12: // 파이어 (Fire) - 아래서 위로 타오르기
      for(int t=0;t<50;t++) { mx->clear();
        for(int x=0;x<32;x++) { int h=random(3,8); for(int y=7;y>=8-h;y--) {
          if(random(10)>(7-y)) mx->setPoint(y,x,true); }}
        mx->update(); delay(60); } break;

    case 13: // DNA 나선 (DNA Helix)
      for(int t=0;t<50;t++) { mx->clear();
        for(int x=0;x<32;x++) { int y1=4+(int)(3*sin((x+t)*0.3)); int y2=4+(int)(3*cos((x+t)*0.3));
          if(y1>=0&&y1<8) mx->setPoint(y1,x,true); if(y2>=0&&y2<8) mx->setPoint(y2,x,true); }
        mx->update(); delay(40); } break;

    case 14: // 셔터 (Shutter) - 위아래에서 닫히고 열리기
      for(int i=0;i<4;i++) { mx->clear(); for(int y=0;y<=i;y++) { mx->setRow(0, MAX_DEVICES-1, y, 0xFF); mx->setRow(0, MAX_DEVICES-1, 7-y, 0xFF); }
        mx->update(); delay(100); }
      delay(200);
      for(int i=3;i>=0;i--) { mx->clear(); for(int y=0;y<=i;y++) { mx->setRow(0, MAX_DEVICES-1, y, 0xFF); mx->setRow(0, MAX_DEVICES-1, 7-y, 0xFF); }
        mx->update(); delay(100); } break;

    case 15: // 이퀄라이저 (Equalizer)
      { uint8_t bars[16]; for(int i=0;i<16;i++) bars[i]=random(1,8);
        for(int t=0;t<60;t++) { mx->clear();
          for(int b=0;b<16;b++) {
            int x = b*2;
            for(int y=7; y>=8-bars[b]; y--) { mx->setPoint(y, x, true); mx->setPoint(y, x+1, true); }
            // 바 높이를 부드럽게 변화
            int target = random(1,9);
            if(bars[b] < target) bars[b]++; else if(bars[b] > target) bars[b]--;
          }
          mx->update(); delay(50); } } break;
  }
  mx->clear(); mx->update();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(OLED_SDA, OLED_SCL);
  if(!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println(F("OLED failed"));
  oled.clearDisplay(); oled.display();

  P.begin();
  P.setIntensity(0);
  P.setZoneEffect(0, true, PA_FLIP_UD);
  P.setZoneEffect(0, true, PA_FLIP_LR);

  P.setIntensity(10);
  int x, dir;

  // 1. 점 1개(1x1) 가로지르기
  x = 0; dir = 1;
  for (int i = 0; i < 64; i++) {
    P.getGraphicObject()->clear();
    P.getGraphicObject()->setPoint(3, x, true);
    P.getGraphicObject()->update();
    x += dir; if (x >= 31 || x <= 0) dir *= -1;
    delay(15);
  }

  // 2. 점 4개(2x2) 가로지르기
  x = 0; dir = 1;
  for (int i = 0; i < 64; i++) {
    P.getGraphicObject()->clear();
    for (int dy=0; dy<2; dy++) for (int dx=0; dx<2; dx++)
      P.getGraphicObject()->setPoint(3+dy, x+dx, true);
    P.getGraphicObject()->update();
    x += dir; if (x >= 30 || x <= 0) dir *= -1;
    delay(15);
  }

  // 3. 점 9개(3x3) 가로지르기
  x = 0; dir = 1;
  for (int i = 0; i < 64; i++) {
    P.getGraphicObject()->clear();
    for (int dy=0; dy<3; dy++) for (int dx=0; dx<3; dx++)
      P.getGraphicObject()->setPoint(2+dy, x+dx, true);
    P.getGraphicObject()->update();
    x += dir; if (x >= 29 || x <= 0) dir *= -1;
    delay(15);
  }

  // 4. 점 16개(4x4) 가로지르기
  x = 0; dir = 1;
  for (int i = 0; i < 64; i++) {
    P.getGraphicObject()->clear();
    for (int dy=0; dy<4; dy++) for (int dx=0; dx<4; dx++)
      P.getGraphicObject()->setPoint(2+dy, x+dx, true);
    P.getGraphicObject()->update();
    x += dir; if (x >= 28 || x <= 0) dir *= -1;
    delay(15);
  }

  // 카운트다운 시퀀스 추가
  P.setIntensity(10);
  
  // 카운트다운용 버퍼
  static char countdownBuf[10];
  
  // 100 ~ 97: 1초에 하나씩 감소
  for (int i = 100; i >= 97; i--) {
    itoa(i, countdownBuf, 10);
    P.displayText(countdownBuf, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    while (!P.displayAnimate());
    delay(1000);
  }

  // 97 ~ 5: 최대한 빠르게 감소
  for (int i = 96; i > 5; i--) {
    itoa(i, countdownBuf, 10);
    P.displayText(countdownBuf, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    while (!P.displayAnimate());
    delay(15);
  }

  // 5 ~ 1: 1초에 하나씩 감소
  for (int i = 5; i >= 1; i--) {
    itoa(i, countdownBuf, 10);
    P.displayText(countdownBuf, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    while (!P.displayAnimate());
    delay(1000);
  }

  // GO!
  P.displayText("GO!", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  while (!P.displayAnimate());
  delay(1000);

  P.setIntensity(0);
  P.displayText("ESP32", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  P.displayAnimate();
  
  // 1초 동안 어두운 상태 유지 (또는 아주 서서히 밝아지기)
  delay(1000); 
  
  // 약 1초 동안 서서히 밝아짐
  for (int i = 0; i <= 15; i++) { 
    P.setIntensity(i); 
    delay(60); 
  }
  
  // 1초 동안 밝은 상태 유지
  delay(1000);
  
  P.getGraphicObject()->clear();
  P.getGraphicObject()->update();
  P.setIntensity(10);

  // WiFi 연결 중 "WiFi..." 느리게 깜빡이기
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  
  bool showText = true;
  while (WiFi.status() != WL_CONNECTED) {
    if (showText) {
      P.displayText("WiFi...", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    } else {
      P.displayText("", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    }
    P.displayAnimate();
    showText = !showText;
    delay(800); // 0.8초 간격으로 느리게 깜빡임
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  configTime(9 * 3600, 0, "pool.ntp.org", "time.nist.gov");
  fetchWeather();
  
  // HELLO 애니메이션부터 바로 시작하도록 설정
  currentState = STATE_TEXT_ANIM;
  currentTextIdx = 0;
  int speed = (textEffects[currentTextIdx] == PA_SCAN_HORIZ || textEffects[currentTextIdx] == PA_OPENING_CURSOR) ? fastDelay : slowDelay;
  P.displayText(effectNames[currentTextIdx], PA_CENTER, speed, 1000, textEffects[currentTextIdx], textEffects[currentTextIdx]);
}

void loop() {
  static unsigned long lastOledMillis = 0;
  if (millis() - lastOledMillis > 1000) { updateOLED(); lastOledMillis = millis(); }

  if (P.displayAnimate()) {
    if (currentState == STATE_WEATHER) {
      currentState = STATE_TEXT_ANIM;
      currentTextIdx = 0;
      int speed = (textEffects[currentTextIdx] == PA_SCAN_HORIZ || textEffects[currentTextIdx] == PA_OPENING_CURSOR) ? fastDelay : slowDelay;
      P.displayText(effectNames[currentTextIdx], PA_CENTER, speed, 1000, textEffects[currentTextIdx], textEffects[currentTextIdx]);
    } 
    else if (currentState == STATE_TEXT_ANIM) {
      currentTextIdx++;
      if (currentTextIdx < totalTextEffects) {
        int speed = (textEffects[currentTextIdx] == PA_SCAN_HORIZ || textEffects[currentTextIdx] == PA_OPENING_CURSOR) ? fastDelay : slowDelay;
        P.displayText(effectNames[currentTextIdx], PA_CENTER, speed, 1000, textEffects[currentTextIdx], textEffects[currentTextIdx]);
      } else {
        currentState = STATE_GRAPHIC_ANIM;
        currentGraphicIdx = 0;
      }
    }
    else if (currentState == STATE_GRAPHIC_ANIM) {
      const int totalGraphicAnims = 16;
      while (currentGraphicIdx < totalGraphicAnims) { runGraphicAnim(currentGraphicIdx); currentGraphicIdx++; }
      currentState = STATE_WEATHER;
      if (millis() - lastWeatherUpdate > updateInterval) fetchWeather();
      else updateWeatherMessage();
      P.displayText(weatherMessage.c_str(), PA_CENTER, weatherDelay, 0, PA_SCROLL_RIGHT, PA_SCROLL_RIGHT);
    }
    P.displayReset();
  }
}
