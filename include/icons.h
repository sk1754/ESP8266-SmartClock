#pragma once
#include <LiquidCrystal_I2C.h>

// 아이콘 슬롯 번호 (0~7번)
#define ICON_WIFI   0
#define ICON_BELL   1
#define ICON_TEMP   2
#define ICON_HUMID  3
#define ICON_MOON   4
#define ICON_ALERT  5

const byte bmpWifi[8] = {
  0b00000, 0b01110, 0b10001, 0b00100,
  0b01010, 0b00000, 0b00100, 0b00000
};

const byte bmpBell[8] = {
  0b00100, 0b01110, 0b01110, 0b01110,
  0b11111, 0b00000, 0b00100, 0b00000
};

const byte bmpTemp[8] = {
  0b00100, 0b01010, 0b01010, 0b01110,
  0b01110, 0b11111, 0b11111, 0b01110
};

const byte bmpHumid[8] = {
  0b00100, 0b00100, 0b01010, 0b01010,
  0b10001, 0b10001, 0b10001, 0b01110
};

const byte bmpMoon[8] = {
  0b01110, 0b11100, 0b11000, 0b11000,
  0b11100, 0b01110, 0b00000, 0b00000
};

const byte bmpAlert[8] = {
  0b00100, 0b01110, 0b01010, 0b01010,
  0b11011, 0b11111, 0b11011, 0b11111
};

inline void registerCustomIcons(LiquidCrystal_I2C &lcd) {
  lcd.createChar(ICON_WIFI,  (uint8_t*)bmpWifi);
  lcd.createChar(ICON_BELL,  (uint8_t*)bmpBell);
  lcd.createChar(ICON_TEMP,  (uint8_t*)bmpTemp);
  lcd.createChar(ICON_HUMID, (uint8_t*)bmpHumid);
  lcd.createChar(ICON_MOON,  (uint8_t*)bmpMoon);
  lcd.createChar(ICON_ALERT, (uint8_t*)bmpAlert);
}