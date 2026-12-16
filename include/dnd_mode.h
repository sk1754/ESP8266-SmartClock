#pragma once
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

#define DND_WAKE_MS 10000  // 방해 금지 중 버튼 입력 시 백라이트 일시 점등 시간 (10초)

struct DndState {
  bool enabled = true;     // 야간 방해 금지 활성화 여부
  int startHour = 0;       // 시작 시각 (00시)
  int endHour = 7;         // 종료 시각 (07시)
  bool forceTest = false;  // 낮 시간 테스트용 강제 진입 플래그

  bool activeNow = false;
  bool backlightOn = true;
  unsigned long wakeUntilMs = 0;
};

DndState dndState;

inline bool isWithinDndHours(int curHour) {
  if (dndState.startHour < dndState.endHour) {
    return (curHour >= dndState.startHour && curHour < dndState.endHour);
  } else if (dndState.startHour > dndState.endHour) {
    // 자정을 넘기는 구간 (예: 23시 ~ 07시)
    return (curHour >= dndState.startHour || curHour < dndState.endHour);
  }
  return false;
}

inline void wakeDisplayTemp(unsigned long durationMs = DND_WAKE_MS) {
  dndState.wakeUntilMs = millis() + durationMs;
}

inline void updateDndState(int curHour, bool alarmRinging, bool timerDone, LiquidCrystal_I2C &lcd) {
  dndState.activeNow = dndState.forceTest || (dndState.enabled && isWithinDndHours(curHour));

  bool tempAwake = (dndState.wakeUntilMs > 0) && ((long)(dndState.wakeUntilMs - millis()) > 0);
  bool wantBacklight = !dndState.activeNow || alarmRinging || timerDone || tempAwake;

  if (wantBacklight != dndState.backlightOn) {
    dndState.backlightOn = wantBacklight;
    if (wantBacklight) {
      lcd.backlight();
      Serial.println("[DND] Backlight ON");
    } else {
      lcd.noBacklight();
      Serial.println("[DND] Backlight OFF (Quiet Mode)");
    }
  }
}