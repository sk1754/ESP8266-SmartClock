#include <Arduino.h>
#include <Wire.h>
#include <ESP8266WiFi.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>

#include "config.h"
#include "icons.h"
#include "env_sensor.h"
#include "alarm_gesture.h"
#include "stopwatch_timer.h"
#include "dnd_mode.h"
#include "web_server.h"

LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

// ── 상태 변수 ──
int currentMode = MODE_CLOCK;
bool lastModeBtn = HIGH;
bool lastUpBtn   = HIGH;
bool lastDownBtn = HIGH;

unsigned long modePressStartMs = 0;
bool modeLongHandled = false;
#define LONG_PRESS_MS 600

unsigned long lastDisplayMs = 0;
unsigned long lastNtpRetryMs = 0;
bool ntpSynced = false;

const char* DAYS_OF_WEEK[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

// ── Wi-Fi 및 NTP 연결 (콜드 부팅 안정화 버전) ──
void connectWiFiAndNTP() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connecting");
  lcd.setCursor(0, 1);

  WiFi.persistent(false);        // 플래시 불필요 쓰기 및 구설정 꼬임 방지
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);   // 끊김 시 자동 재연결
  WiFi.disconnect();
  delay(200);                    // 콜드 부팅 직후 전원·RF 안정화 대기
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 30) {
    delay(500);
    lcd.print(".");
    if (retry == 15) {
      lcd.setCursor(0, 1);
      lcd.print("                ");
      lcd.setCursor(0, 1);
    }
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Connected! IP: " + WiFi.localIP().toString());
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected!");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP());
    delay(2500);  // 웹 접속용 IP 확인 시간

    // 국내 NTP 서버를 1순위로 설정 (KST = UTC+9)
    configTime(9 * 3600, 0, "kr.pool.ntp.org", "pool.ntp.org", "time.google.com");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Syncing NTP...");

    int ntpRetry = 0;
    while (time(nullptr) < 1700000000 && ntpRetry < 20) {
      delay(500);
      ntpRetry++;
    }

    if (time(nullptr) >= 1700000000) {
      ntpSynced = true;
      Serial.println("[NTP] Sync complete.");
    } else {
      Serial.println("[NTP] Initial sync delayed, will retry in loop.");
    }
  } else {
    Serial.println("\n[WiFi] Failed! Will retry in background.");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Retrying...");
    delay(1500);
  }
  lcd.clear();
}

// ── 부팅 후 미동기화 시 10초마다 자동 재시도 ──
void ensureWiFiAndNTP() {
  if (time(nullptr) >= 1700000000) {
    if (!ntpSynced) {
      ntpSynced = true;
      Serial.println("[NTP] Background sync succeeded!");
      lastDisplayMs = 0;
    }
    return;
  }

  if (millis() - lastNtpRetryMs < 10000) return;
  lastNtpRetryMs = millis();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Reconnecting...");
    WiFi.reconnect();
  } else {
    Serial.println("[NTP] Retrying NTP sync...");
    configTime(9 * 3600, 0, "kr.pool.ntp.org", "pool.ntp.org", "time.google.com");
  }
}

// ── 알람 / 타이머 설정 값 변경 ──
void adjustAlarmField(int dir) {
  switch (alarmState.editField) {
    case EDIT_HOUR:   alarmState.hour = (alarmState.hour + dir + 24) % 24; break;
    case EDIT_MIN:    alarmState.min  = (alarmState.min + dir + 60) % 60;  break;
    case EDIT_ENABLE: alarmState.enabled = !alarmState.enabled;            break;
    case EDIT_MELODY: alarmState.melody = (alarmState.melody + dir + MELODY_COUNT) % MELODY_COUNT; break;
  }
  lastDisplayMs = 0;
}

void adjustTimerField(int dir) {
  if (timerState.editField == TM_EDIT_MIN) {
    timerState.setMin = (timerState.setMin + dir + 100) % 100;
  } else if (timerState.editField == TM_EDIT_SEC) {
    timerState.setSec = (timerState.setSec + dir + 60) % 60;
  }
  timerState.remainingMs = getTimerSetMs();
  lastDisplayMs = 0;
}

// ── 버튼 입력 처리 ──
void handleButtons() {
  bool curMode = digitalRead(BTN_MODE);
  bool curUp   = digitalRead(BTN_UP);
  bool curDown = digitalRead(BTN_DOWN);

  bool anyJustPressed = (curMode == LOW && lastModeBtn == HIGH) ||
                        (curUp == LOW && lastUpBtn == HIGH) ||
                        (curDown == LOW && lastDownBtn == HIGH);

  // 1. 기상 알람 울림 중: 버튼 무효 (초음파 3초 흔들기 전용)
  if (alarmState.isRinging) {
    lastModeBtn = curMode; lastUpBtn = curUp; lastDownBtn = curDown;
    return;
  }

  // 2. 타이머 종료 알림음 울림 중: 아무 버튼이나 누르면 종료
  if (timerState.done && anyJustPressed) {
    stopTimerAlarm();
    lastDisplayMs = 0;
    delay(200);
    lastModeBtn = curMode; lastUpBtn = curUp; lastDownBtn = curDown;
    return;
  }

  // 3. 야간 방해 금지로 화면이 꺼져 있을 때: 첫 버튼 입력은 화면 깨우기(10초)
  if (!dndState.backlightOn && anyJustPressed) {
    wakeDisplayTemp();
    delay(200);
    lastModeBtn = curMode; lastUpBtn = curUp; lastDownBtn = curDown;
    return;
  }
  if (dndState.activeNow && anyJustPressed) {
    wakeDisplayTemp();
  }

  // 4. MODE 버튼 (짧게 vs 길게 0.6초)
  if (curMode == LOW && lastModeBtn == HIGH) {
    modePressStartMs = millis();
    modeLongHandled = false;
  }
  if (curMode == LOW && !modeLongHandled && (millis() - modePressStartMs >= LONG_PRESS_MS)) {
    modeLongHandled = true;
    if (currentMode == MODE_CLOCK) {
      dndState.forceTest = !dndState.forceTest;
      if (dndState.forceTest) dndState.wakeUntilMs = 0;
      Serial.printf("[DND] Force Test: %s\n", dndState.forceTest ? "ON" : "OFF");
      lastDisplayMs = 0;
    } else if (currentMode == MODE_ALARM) {
      alarmState.editField = (alarmState.editField == EDIT_NONE) ? EDIT_HOUR : EDIT_NONE;
      lcd.clear();
      lastDisplayMs = 0;
    } else if (currentMode == MODE_TIMER) {
      timerState.running = false;
      timerState.editField = (timerState.editField == TM_EDIT_NONE) ? TM_EDIT_MIN : TM_EDIT_NONE;
      lcd.clear();
      lastDisplayMs = 0;
    }
  }
  if (curMode == HIGH && lastModeBtn == LOW) {
    if (!modeLongHandled && (millis() - modePressStartMs >= 30)) {
      if (currentMode == MODE_ALARM && alarmState.editField != EDIT_NONE) {
        alarmState.editField++;
        if (alarmState.editField > EDIT_MELODY) alarmState.editField = EDIT_NONE;
        lcd.clear();
        lastDisplayMs = 0;
      } else if (currentMode == MODE_TIMER && timerState.editField != TM_EDIT_NONE) {
        timerState.editField++;
        if (timerState.editField > TM_EDIT_SEC) timerState.editField = TM_EDIT_NONE;
        lcd.clear();
        lastDisplayMs = 0;
      } else {
        currentMode = (currentMode + 1) % MODE_COUNT;
        lcd.clear();
        lastDisplayMs = 0;
        Serial.printf("[BTN] MODE -> %d\n", currentMode);
      }
    }
  }

  // 5. UP 버튼
  if (curUp == LOW && lastUpBtn == HIGH) {
    if (currentMode == MODE_ALARM) {
      if (alarmState.editField != EDIT_NONE) adjustAlarmField(1);
      else { lcd.clear(); triggerAlarm(true); }
    } else if (currentMode == MODE_STOPWATCH) {
      toggleStopwatch();
      lastDisplayMs = 0;
    } else if (currentMode == MODE_TIMER) {
      if (timerState.editField != TM_EDIT_NONE) adjustTimerField(1);
      else { startOrPauseTimer(); lastDisplayMs = 0; }
    }
    delay(50);
  }

  // 6. DOWN 버튼
  if (curDown == LOW && lastDownBtn == HIGH) {
    if (currentMode == MODE_CLOCK) {
      dndState.enabled = !dndState.enabled;
      if (!dndState.enabled) dndState.forceTest = false;
      Serial.printf("[DND] Enabled: %s\n", dndState.enabled ? "ON" : "OFF");
      lastDisplayMs = 0;
    } else if (currentMode == MODE_ENV && envData.alertActive) {
      envData.alertMuted = !envData.alertMuted;
      noTone(PIN_BUZZER);
      lastDisplayMs = 0;
    } else if (currentMode == MODE_ALARM) {
      if (alarmState.editField != EDIT_NONE) adjustAlarmField(-1);
      else { alarmState.enabled = !alarmState.enabled; lastDisplayMs = 0; }
    } else if (currentMode == MODE_STOPWATCH) {
      resetStopwatch();
      lastDisplayMs = 0;
    } else if (currentMode == MODE_TIMER) {
      if (timerState.editField != TM_EDIT_NONE) adjustTimerField(-1);
      else { resetTimer(); lastDisplayMs = 0; }
    }
    delay(50);
  }

  lastModeBtn = curMode;
  lastUpBtn   = curUp;
  lastDownBtn = curDown;
}

// ── 화면 그리기 ──
void updateDisplay() {
  unsigned long interval = (alarmState.isRinging || (currentMode == MODE_STOPWATCH && swState.running)) ? 80 : 250;
  if (millis() - lastDisplayMs < interval) return;
  lastDisplayMs = millis();

  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);

  char buf[17];

  if (alarmState.lastDismissedMs > 0 && (millis() - alarmState.lastDismissedMs < 1500)) {
    lcd.setCursor(0, 0); lcd.print("  Good Morning! ");
    lcd.setCursor(0, 1); lcd.print("Alarm Dismissed ");
    return;
  }

  if (alarmState.isRinging) {
    lcd.setCursor(0, 0);
    if ((millis() / 400) % 2 == 0) {
      lcd.write((uint8_t)ICON_BELL);
      snprintf(buf, sizeof(buf), " WAKE UP! %02d:%02d", t.tm_hour, t.tm_min);
      lcd.print(buf);
    } else {
      lcd.print(" Wave Hand 3sec ");
    }
    int blocks = getWaveProgressBlocks(10);
    lcd.setCursor(0, 1);
    lcd.print("Wave[");
    for (int i = 0; i < 10; i++) lcd.print(i < blocks ? "#" : "-");
    lcd.print("]");
    return;
  }

  if (timerState.done) {
    lcd.setCursor(0, 0);
    lcd.print(((millis() / 400) % 2 == 0) ? "  TIMER DONE!!  " : "                ");
    lcd.setCursor(0, 1);
    lcd.print("Press Any Button");
    return;
  }

  switch (currentMode) {
    case MODE_CLOCK: {
      snprintf(buf, sizeof(buf), "%04d/%02d/%02d %s ",
               t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, DAYS_OF_WEEK[t.tm_wday]);
      lcd.setCursor(0, 0); lcd.print(buf);
      lcd.setCursor(15, 0);
      if (WiFi.status() == WL_CONNECTED) lcd.write((uint8_t)ICON_WIFI);
      else lcd.print("X");

      snprintf(buf, sizeof(buf), "%02d:%02d:%02d  ", t.tm_hour, t.tm_min, t.tm_sec);
      lcd.setCursor(0, 1); lcd.print(buf);
      lcd.setCursor(10, 1);
      if (envData.alertActive && !dndState.activeNow && ((millis() / 500) % 2 == 0)) {
        lcd.write((uint8_t)ICON_ALERT);
      } else {
        lcd.print(" ");
      }
      lcd.print(" ");
      if (alarmState.enabled) lcd.write((uint8_t)ICON_BELL);
      else lcd.print(" ");
      lcd.print(" ");
      if (dndState.enabled || dndState.forceTest) lcd.write((uint8_t)ICON_MOON);
      else lcd.print(" ");
      lcd.print(dndState.forceTest ? "T" : " ");
      break;
    }

    case MODE_ENV: {
      if (envData.error) {
        lcd.setCursor(0, 0); lcd.print("DHT11 Sensor    ");
        lcd.setCursor(0, 1); lcd.print("Reading...      ");
        break;
      }
      lcd.setCursor(0, 0);
      lcd.write((uint8_t)ICON_TEMP);
      snprintf(buf, sizeof(buf), "%2dC  ", (int)envData.temp);
      lcd.print(buf);
      lcd.write((uint8_t)ICON_HUMID);
      snprintf(buf, sizeof(buf), "%2d%%    ", (int)envData.humid);
      lcd.print(buf);
      lcd.setCursor(15, 0);
      if (envData.alertActive) lcd.write((uint8_t)ICON_ALERT);
      else lcd.print(" ");

      bool showAlertLine = envData.alertActive && ((millis() / 3000) % 2 == 1);
      lcd.setCursor(0, 1);
      if (showAlertLine) snprintf(buf, sizeof(buf), "%-16s", envData.alertMsg);
      else snprintf(buf, sizeof(buf), "DI:%2d %-10s", (int)envData.di, envData.diGrade);
      lcd.print(buf);
      break;
    }

    case MODE_ALARM: {
      lcd.setCursor(0, 0);
      lcd.write((uint8_t)ICON_BELL);
      if (alarmState.editField == EDIT_NONE) {
        snprintf(buf, sizeof(buf), " %02d:%02d  %-3s    ",
                 alarmState.hour, alarmState.min, alarmState.enabled ? "ON" : "OFF");
        lcd.print(buf);
        lcd.setCursor(0, 1);
        snprintf(buf, sizeof(buf), "M:%-9s UP:T", MELODIES[alarmState.melody].name);
        lcd.print(buf);
      } else {
        const char* tag = "";
        if (alarmState.editField == EDIT_HOUR)   tag = "Set [Hour]   ";
        if (alarmState.editField == EDIT_MIN)    tag = "Set [Min]    ";
        if (alarmState.editField == EDIT_ENABLE) tag = "Set [ON/OFF] ";
        if (alarmState.editField == EDIT_MELODY) tag = "Set [Melody] ";
        lcd.print(" "); lcd.print(tag);

        lcd.setCursor(0, 1);
        if (alarmState.editField == EDIT_MELODY) {
          snprintf(buf, sizeof(buf), "-> %d:%-11s", alarmState.melody + 1, MELODIES[alarmState.melody].name);
        } else {
          snprintf(buf, sizeof(buf), "-> %02d:%02d  %-5s",
                   alarmState.hour, alarmState.min, alarmState.enabled ? "ON" : "OFF");
        }
        lcd.print(buf);
      }
      break;
    }

    case MODE_STOPWATCH: {
      unsigned long e = getStopwatchElapsedMs();
      int mm = (e / 60000) % 100;
      int ss = (e / 1000) % 60;
      int cs = (e % 1000) / 10;

      lcd.setCursor(0, 0);
      snprintf(buf, sizeof(buf), "Stopwatch %s", swState.running ? "[RUN] " : "[STOP]");
      lcd.print(buf);
      lcd.setCursor(0, 1);
      snprintf(buf, sizeof(buf), " %02d:%02d.%02d  DN:0 ", mm, ss, cs);
      lcd.print(buf);
      break;
    }

    case MODE_TIMER: {
      lcd.setCursor(0, 0);
      if (timerState.editField == TM_EDIT_NONE) {
        unsigned long rem = getTimerRemainingMs();
        int rm = (rem / 60000) % 100;
        int rs = (rem / 1000) % 60;
        snprintf(buf, sizeof(buf), "Timer     %s", timerState.running ? "[RUN] " : "[STOP]");
        lcd.print(buf);
        lcd.setCursor(0, 1);
        snprintf(buf, sizeof(buf), " %02d:%02d   UP:Go  ", rm, rs);
        lcd.print(buf);
      } else {
        lcd.print(timerState.editField == TM_EDIT_MIN ? "Timer Set [Min] " : "Timer Set [Sec] ");
        lcd.setCursor(0, 1);
        snprintf(buf, sizeof(buf), "-> %02dm %02ds      ", timerState.setMin, timerState.setSec);
        lcd.print(buf);
      }
      break;
    }
  }
}

void setup() {
  Serial.begin(115200, SERIAL_8N1, SERIAL_TX_ONLY);
  delay(500);  // USB 전원 인가 직후 전압 안정화 대기

  pinMode(BTN_MODE, INPUT_PULLUP);
  pinMode(BTN_UP,   INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);

  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  registerCustomIcons(lcd);

  initEnvSensor();
  initAlarmGesture();
  connectWiFiAndNTP();
  initWebServer();
}

void loop() {
  ensureWiFiAndNTP();  // 미동기화 시 10초마다 자동 재시도
  handleWebServer();

  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);

  handleButtons();
  updateAlarmAndGesture(t.tm_hour, t.tm_min);
  updateTimer(alarmState.isRinging);
  updateDndState(t.tm_hour, alarmState.isRinging, timerState.done, lcd);
  updateEnvSensor(alarmState.isRinging || timerState.done || dndState.activeNow);
  updateDisplay();
}