#pragma once
#include <Arduino.h>

// ── Wi-Fi 설정 (반드시 2.4GHz Wi-Fi 사용) ──
#define WIFI_SSID "403CLASS"
#define WIFI_PASS "403CLASS"

// ── 핀 맵 (테스트 완료된 배선 기준) ──
#define PIN_SDA      D2
#define PIN_SCL      D1
#define PIN_DHT      D5
#define PIN_TRIG     D6
#define PIN_ECHO     D7
#define PIN_BUZZER   D8

#define BTN_MODE     D3   // 화면 모드 전환
#define BTN_UP       D4   // 시작/정지, 값 증가
#define BTN_DOWN     3    // 초기화, 값 감소 (RX 핀 = GPIO 3)

// ── LCD 설정 ──
#define LCD_ADDR     0x27 // 화면 안 나오면 0x3F로 변경
#define LCD_COLS     16
#define LCD_ROWS     2

// ── 화면 모드 정의 ──
enum ClockMode {
  MODE_CLOCK = 0,   // 메인 시계
  MODE_ENV,         // 온습도 & 불쾌지수 (2단계)
  MODE_ALARM,       // 알람 설정 (3단계)
  MODE_STOPWATCH,   // 스톱워치 (4단계)
  MODE_TIMER,       // 타이머 (4단계)
  MODE_COUNT        // 전체 모드 개수 (5개)
};