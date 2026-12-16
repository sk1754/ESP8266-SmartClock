#pragma once
#include <Arduino.h>
#include <DHT.h>
#include "config.h"

#define DHT_TYPE          DHT11
#define HUMID_HIGH_LIMIT  70.0f   // 과습 환기 기준 (%)
#define HUMID_LOW_LIMIT   30.0f   // 건조 경보 기준 (%)
#define DI_ALERT_LIMIT    78.0f   // 불쾌지수 경보 기준
#define ALERT_COOLDOWN_MS 300000  // 경보음 재울림 간격 (5분)

DHT dht(PIN_DHT, DHT_TYPE);

struct EnvData {
  float temp = 0.0f;
  float humid = 0.0f;
  float di = 0.0f;
  bool error = true;
  bool alertActive = false;
  bool alertMuted = false;
  const char* diGrade = "---";
  const char* alertMsg = "";
};

EnvData envData;

// 내부 타이머 변수
static unsigned long lastDhtReadMs = 0;
static unsigned long lastAlertBeepMs = 0;
static bool wasAlertActive = false;

// 비차단(Non-blocking) 2연타 경고음 상태
static int alertBeepStep = 0;
static unsigned long alertBeepTimer = 0;

inline void initEnvSensor() {
  dht.begin();
}

inline float calcDiscomfortIndex(float t, float h) {
  return 0.81f * t + 0.01f * h * (0.99f * t - 14.99f) + 46.3f;
}

inline const char* getDIGrade(float di) {
  if (di >= 80.0f) return "Very Hot";
  if (di >= 75.0f) return "Hot";
  if (di >= 68.0f) return "Good";
  return "Cool";
}

inline void triggerEnvAlertBeep() {
  alertBeepStep = 1;
  alertBeepTimer = millis();
  tone(PIN_BUZZER, 1800);
}

inline void updateEnvAlertBuzzer() {
  if (alertBeepStep == 0) return;

  unsigned long nowMs = millis();
  if (alertBeepStep == 1 && nowMs - alertBeepTimer >= 120) {
    noTone(PIN_BUZZER);
    alertBeepStep = 2;
    alertBeepTimer = nowMs;
  } else if (alertBeepStep == 2 && nowMs - alertBeepTimer >= 100) {
    tone(PIN_BUZZER, 2200);
    alertBeepStep = 3;
    alertBeepTimer = nowMs;
  } else if (alertBeepStep == 3 && nowMs - alertBeepTimer >= 150) {
    noTone(PIN_BUZZER);
    alertBeepStep = 0;
  }
}

inline void updateEnvSensor(bool isQuietMode = false) {
  updateEnvAlertBuzzer();

  // DHT11은 2.5초 간격으로 측정
  if (millis() - lastDhtReadMs < 2500) return;
  lastDhtReadMs = millis();

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    envData.error = true;
    Serial.println("[DHT11] Read failed!");
    return;
  }

  envData.error = false;
  envData.temp = t;
  envData.humid = h;
  envData.di = calcDiscomfortIndex(t, h);
  envData.diGrade = getDIGrade(envData.di);

  // 환기 및 쾌적도 경보 판정
  if (h >= HUMID_HIGH_LIMIT) {
    envData.alertActive = true;
    envData.alertMsg = "VENT! High Hum";
  } else if (h <= HUMID_LOW_LIMIT) {
    envData.alertActive = true;
    envData.alertMsg = "DRY! Humidify";
  } else if (envData.di >= DI_ALERT_LIMIT) {
    envData.alertActive = true;
    envData.alertMsg = "VENT! High DI";
  } else {
    envData.alertActive = false;
    envData.alertMsg = "";
    envData.alertMuted = false; // 정상 범위 복귀 시 음소거 자동 해제
  }

  // 경보 새로 진입 또는 쿨타임 경과 시 알림음 (야간 방해 금지·음소거 시 생략)
  bool cooldownDone = (millis() - lastAlertBeepMs >= ALERT_COOLDOWN_MS);
  if (envData.alertActive && !envData.alertMuted && !isQuietMode) {
    if (!wasAlertActive || cooldownDone) {
      triggerEnvAlertBeep();
      lastAlertBeepMs = millis();
      Serial.printf("[ENV ALERT] %s (T:%.1f H:%.1f DI:%.1f)\n",
                    envData.alertMsg, t, h, envData.di);
    }
  }
  wasAlertActive = envData.alertActive;
}