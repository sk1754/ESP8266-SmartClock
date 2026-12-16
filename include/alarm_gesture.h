#pragma once
#include <Arduino.h>
#include "config.h"

#ifndef PIN_TRIG
  #define PIN_TRIG D6
#endif
#ifndef PIN_ECHO
  #define PIN_ECHO D7
#endif
#ifndef PIN_BUZZER
  #define PIN_BUZZER D8
#endif

// ── 알람 설정 편집 단계 상수 (main.cpp 호환) ────────────────
enum AlarmEditField {
  EDIT_NONE = 0,
  EDIT_HOUR,
  EDIT_MIN,
  EDIT_ENABLE,
  EDIT_MELODY
};

// ── 제스처(손 흔들기) 튜닝 상수 ─────────────────────────────
#define WAVE_NEAR_CM           15.0f  // 손 감지 기준 (이하)
#define WAVE_FAR_CM            25.0f  // 손 빠짐 기준 (이상)
#define WAVE_TARGET_COUNT      10     // 해제 목표 전환 횟수 (10회 = 왕복 5회)
#define WAVE_SAMPLE_MS         60     // 초음파 측정 주기 (ms)
#define WAVE_DEBOUNCE_MS       120    // 최소 상태 전환 간격 (노이즈 방지)
#define WAVE_DECAY_DELAY_MS    2500   // 움직임 없을 때 게이지 감소 시작 시간 (ms)
#define WAVE_DECAY_STEP_MS     600    // 게이지 1칸 감소 주기 (ms)

// ── 7가지 알람 멜로디 정의 ──────────────────────────────────
struct Melody {
  const char* name;
  const int* notes;
  const int* durations;
  int length;
};

// 1. 슈퍼 마리오 (Super Mario)
static const int MEL_MARIO_N[]    = { 659, 0, 659, 0, 659, 0, 523, 659, 0, 784, 0, 392, 0 };
static const int MEL_MARIO_D[]    = { 140, 40, 140, 140, 140, 140, 140, 220, 80, 280, 180, 280, 300 };

// 2. 스타 워즈 (Star Wars - Imperial March)
static const int MEL_STARWARS_N[] = { 440, 0, 440, 0, 440, 0, 349, 523, 440, 0, 349, 523, 440, 0 };
static const int MEL_STARWARS_D[] = { 360, 60, 360, 60, 360, 60, 280, 140, 360, 60, 280, 140, 550, 300 };

// 3. 단순 비프음 (Beep)
static const int MEL_BEEP_N[]     = { 1047, 0, 1047, 0 };
static const int MEL_BEEP_D[]     = { 200, 150, 200, 450 };

// 4. 오징어게임 (Squid Game - 무궁화 꽃이 피었습니다)
static const int MEL_SQUID_N[]    = { 659, 880, 0, 880, 0, 880, 784, 880, 0, 880, 659, 0, 659, 784, 0 };
static const int MEL_SQUID_D[]    = { 250, 220, 40, 220, 40, 320, 220, 220, 40, 220, 220, 40, 220, 420, 350 };

// 5. 코핀 댄스 (Coffin Dance)
static const int MEL_COFFIN_N[]   = { 440, 0, 440, 659, 587, 523, 494, 0, 494, 0, 494, 587, 523, 494, 440, 0, 440, 1047, 988, 1047, 988, 1047, 0 };
static const int MEL_COFFIN_D[]   = { 160, 30, 160, 180, 180, 180, 160, 30, 160, 30, 160, 180, 180, 180, 160, 30, 160, 160, 160, 160, 160, 220, 250 };

// 6. 해리포터 (Harry Potter - Hedwig's Theme)
static const int MEL_HARRY_N[]    = { 494, 659, 784, 740, 659, 988, 880, 740, 659, 784, 740, 622, 698, 494, 0 };
static const int MEL_HARRY_D[]    = { 250, 375, 125, 250, 500, 250, 650, 650, 375, 125, 250, 500, 250, 650, 300 };

// 7. 팩맨 인트로 (Pac-Man)
static const int MEL_PACMAN_N[]   = { 494, 988, 740, 622, 988, 740, 622, 0, 523, 1047, 784, 659, 1047, 784, 659, 0 };
static const int MEL_PACMAN_D[]   = { 120, 120, 120, 120, 90, 180, 220, 60, 120, 120, 120, 120, 90, 180, 220, 300 };

static const Melody MELODIES[] = {
  { "Super Mario",  MEL_MARIO_N,    MEL_MARIO_D,    (int)(sizeof(MEL_MARIO_N) / sizeof(MEL_MARIO_N[0])) },
  { "Star Wars",    MEL_STARWARS_N, MEL_STARWARS_D, (int)(sizeof(MEL_STARWARS_N) / sizeof(MEL_STARWARS_N[0])) },
  { "Beep",         MEL_BEEP_N,     MEL_BEEP_D,     (int)(sizeof(MEL_BEEP_N) / sizeof(MEL_BEEP_N[0])) },
  { "Squid Game",   MEL_SQUID_N,    MEL_SQUID_D,    (int)(sizeof(MEL_SQUID_N) / sizeof(MEL_SQUID_N[0])) },
  { "Coffin Dance", MEL_COFFIN_N,   MEL_COFFIN_D,   (int)(sizeof(MEL_COFFIN_N) / sizeof(MEL_COFFIN_N[0])) },
  { "Harry Potter", MEL_HARRY_N,    MEL_HARRY_D,    (int)(sizeof(MEL_HARRY_N) / sizeof(MEL_HARRY_N[0])) },
  { "Pac-Man",      MEL_PACMAN_N,   MEL_PACMAN_D,   (int)(sizeof(MEL_PACMAN_N) / sizeof(MEL_PACMAN_N[0])) }
};
static const int MELODY_COUNT = sizeof(MELODIES) / sizeof(MELODIES[0]);

// ── 알람 및 제스처 상태 구조체 ─────────────────────────────
struct AlarmState {
  int hour = 7;
  int min = 0;
  bool enabled = false;
  int melody = 0;
  int editField = EDIT_NONE;         // main.cpp 버튼 편집용
  bool isRinging = false;
  unsigned long lastDismissedMs = 0; // 해제 완료 메시지 표시용 타임스탬프

  // 손 흔들기 제스처 상태
  int waveCount = 0;
  int gestureProgress = 0;
  bool handNear = false;
  unsigned long lastSampleMs = 0;
  unsigned long lastWaveMs = 0;
  unsigned long lastDecayMs = 0;

  // 비차단(non-blocking) 멜로디 재생 상태
  int noteIndex = 0;
  unsigned long noteStartMs = 0;
  int lastTriggeredKey = -1;
};

AlarmState alarmState;

// ── 초음파 거리 측정 (cm) ──────────────────────────────────
float readUltrasonicCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long dur = pulseIn(PIN_ECHO, HIGH, 15000UL);
  if (dur == 0) return 999.0f;
  return (dur * 0.0343f) / 2.0f;
}

// ── 초기화 ─────────────────────────────────────────────────
void initAlarmGesture() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  noTone(PIN_BUZZER);
}

// ── 알람 중지 ──────────────────────────────────────────────
void stopAlarm(bool recordDismiss = false) {
  alarmState.isRinging = false;
  alarmState.waveCount = 0;
  alarmState.gestureProgress = 0;
  alarmState.handNear = false;
  if (recordDismiss) {
    alarmState.lastDismissedMs = millis();
  }
  noTone(PIN_BUZZER);
}

// ── 알람 시작 (isTest = true면 테스트 울림) ────────────────
void triggerAlarm(bool isTest = false) {
  (void)isTest;
  alarmState.isRinging = true;
  alarmState.waveCount = 0;
  alarmState.gestureProgress = 0;
  alarmState.noteIndex = 0;
  alarmState.noteStartMs = 0;

  unsigned long now = millis();
  alarmState.lastSampleMs = now;
  alarmState.lastWaveMs = now;
  alarmState.lastDecayMs = now;

  // 시작 시 이미 센서 앞에 놓인 정지 물체를 초기 상태로 기록
  float initDist = readUltrasonicCm();
  alarmState.handNear = (initDist <= WAVE_NEAR_CM);
}

// ── 멜로디 비차단 재생 ─────────────────────────────────────
void updateAlarmMelody() {
  if (!alarmState.isRinging) return;

  const Melody& m = MELODIES[constrain(alarmState.melody, 0, MELODY_COUNT - 1)];
  unsigned long now = millis();

  if (alarmState.noteStartMs == 0 || (now - alarmState.noteStartMs >= (unsigned long)m.durations[alarmState.noteIndex])) {
    if (alarmState.noteStartMs != 0) {
      alarmState.noteIndex = (alarmState.noteIndex + 1) % m.length;
    }
    alarmState.noteStartMs = now;

    int freq = m.notes[alarmState.noteIndex];
    if (freq > 0) tone(PIN_BUZZER, freq);
    else          noTone(PIN_BUZZER);
  }
}

// ── 손 흔들기(히스테리시스 + 자동 감소) 감지 ───────────────
void updateWaveGesture() {
  if (!alarmState.isRinging) return;

  unsigned long now = millis();

  if (now - alarmState.lastSampleMs >= WAVE_SAMPLE_MS) {
    alarmState.lastSampleMs = now;
    float dist = readUltrasonicCm();

    bool toggled = false;
    if (!alarmState.handNear && dist <= WAVE_NEAR_CM) {
      if (now - alarmState.lastWaveMs >= WAVE_DEBOUNCE_MS) {
        alarmState.handNear = true;
        toggled = true;
      }
    } else if (alarmState.handNear && dist >= WAVE_FAR_CM) {
      if (now - alarmState.lastWaveMs >= WAVE_DEBOUNCE_MS) {
        alarmState.handNear = false;
        toggled = true;
      }
    }

    if (toggled) {
      alarmState.waveCount++;
      alarmState.lastWaveMs = now;
      alarmState.lastDecayMs = now;
      alarmState.gestureProgress = constrain((alarmState.waveCount * 100) / WAVE_TARGET_COUNT, 0, 100);

      if (alarmState.waveCount >= WAVE_TARGET_COUNT) {
        stopAlarm(true);
        tone(PIN_BUZZER, 1047, 100);
        delay(120);
        tone(PIN_BUZZER, 1568, 150);
        return;
      }
    }
  }

  // 2.5초간 흔들림이 없으면 게이지 1칸씩 감소
  if (alarmState.waveCount > 0 && (now - alarmState.lastWaveMs >= WAVE_DECAY_DELAY_MS)) {
    if (now - alarmState.lastDecayMs >= WAVE_DECAY_STEP_MS) {
      alarmState.lastDecayMs = now;
      alarmState.waveCount--;
      alarmState.gestureProgress = (alarmState.waveCount * 100) / WAVE_TARGET_COUNT;
    }
  }
}

// ── LCD 게이지 블록 수 반환 (main.cpp 호환) ────────────────
int getWaveProgressBlocks(int totalBlocks) {
  return constrain((alarmState.waveCount * totalBlocks) / WAVE_TARGET_COUNT, 0, totalBlocks);
}

// ── 메인 루프 통합 호출 함수 (main.cpp 호환) ───────────────
void updateAlarmAndGesture(int curHour, int curMin) {
  if (alarmState.enabled && !alarmState.isRinging) {
    int key = curHour * 60 + curMin;
    if (curHour == alarmState.hour && curMin == alarmState.min) {
      if (alarmState.lastTriggeredKey != key) {
        alarmState.lastTriggeredKey = key;
        triggerAlarm(false);
      }
    } else if (alarmState.lastTriggeredKey != -1 && alarmState.lastTriggeredKey != key) {
      alarmState.lastTriggeredKey = -1;
    }
  }

  if (alarmState.isRinging) {
    updateAlarmMelody();
    updateWaveGesture();
  }
}