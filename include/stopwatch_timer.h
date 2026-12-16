#pragma once
#include <Arduino.h>
#include "config.h"

// ── 스톱워치 상태 ──
struct StopwatchState {
  bool running = false;
  unsigned long startMs = 0;
  unsigned long elapsedMs = 0;
};

StopwatchState swState;

inline unsigned long getStopwatchElapsedMs() {
  return swState.running ? (millis() - swState.startMs) : swState.elapsedMs;
}

inline void toggleStopwatch() {
  if (!swState.running) {
    swState.startMs = millis() - swState.elapsedMs;
    swState.running = true;
    Serial.println("[SW] Started");
  } else {
    swState.elapsedMs = millis() - swState.startMs;
    swState.running = false;
    Serial.println("[SW] Paused");
  }
}

inline void resetStopwatch() {
  swState.running = false;
  swState.elapsedMs = 0;
  Serial.println("[SW] Reset");
}

// ── 카운트다운 타이머 상태 ──
enum TimerEditField {
  TM_EDIT_NONE = 0,
  TM_EDIT_MIN,
  TM_EDIT_SEC
};

struct TimerState {
  int setMin = 5;
  int setSec = 0;
  bool running = false;
  bool done = false;
  int editField = TM_EDIT_NONE;

  unsigned long startMs = 0;
  unsigned long remainingMs = 300000;  // 기본 5분
};

TimerState timerState;
static unsigned long timerBeepPrevMs = 0;
static bool timerBeepOn = false;

inline unsigned long getTimerSetMs() {
  return ((unsigned long)timerState.setMin * 60UL + (unsigned long)timerState.setSec) * 1000UL;
}

inline unsigned long getTimerRemainingMs() {
  if (timerState.done) return 0;
  if (!timerState.running) return timerState.remainingMs;
  unsigned long elapsed = millis() - timerState.startMs;
  if (elapsed >= timerState.remainingMs) return 0;
  return timerState.remainingMs - elapsed;
}

inline void startOrPauseTimer() {
  if (timerState.done) {
    timerState.done = false;
    noTone(PIN_BUZZER);
    timerState.remainingMs = getTimerSetMs();
    return;
  }

  if (!timerState.running) {
    if (timerState.remainingMs == 0) {
      timerState.remainingMs = getTimerSetMs();
    }
    if (timerState.remainingMs == 0) return;
    timerState.startMs = millis();
    timerState.running = true;
    Serial.println("[TIMER] Started");
  } else {
    timerState.remainingMs = getTimerRemainingMs();
    timerState.running = false;
    Serial.println("[TIMER] Paused");
  }
}

inline void resetTimer() {
  timerState.running = false;
  timerState.done = false;
  timerState.remainingMs = getTimerSetMs();
  noTone(PIN_BUZZER);
  Serial.println("[TIMER] Reset");
}

inline void stopTimerAlarm() {
  if (timerState.done) {
    timerState.done = false;
    timerState.remainingMs = getTimerSetMs();
    noTone(PIN_BUZZER);
    Serial.println("[TIMER] Alarm Stopped");
  }
}

inline void updateTimer(bool alarmRinging) {
  // 1. 카운트다운 종료 체크
  if (timerState.running) {
    if (millis() - timerState.startMs >= timerState.remainingMs) {
      timerState.running = false;
      timerState.remainingMs = 0;
      timerState.done = true;
      timerBeepPrevMs = 0;
      timerBeepOn = false;
      Serial.println("[TIMER] Done!");
    }
  }

  // 2. 타이머 종료 알림음 (기상 알람이 울리는 중이면 양보)
  if (timerState.done && !alarmRinging) {
    unsigned long nowMs = millis();
    unsigned long interval = timerBeepOn ? 180 : 420;
    if (nowMs - timerBeepPrevMs >= interval) {
      timerBeepPrevMs = nowMs;
      timerBeepOn = !timerBeepOn;
      if (timerBeepOn) tone(PIN_BUZZER, 2400);
      else noTone(PIN_BUZZER);
    }
  }
}