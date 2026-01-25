#include <Arduino.h>
#include <Wire.h>

#include "main.h"
#include "gps.h"
#include "lcd.h"

inline void watchdogInit(void) {
  IWDG->KR = 0xCC;   // start
  IWDG->KR = 0x55;   // unlock
  IWDG->PR = 0x06;   // prescaler 256
  IWDG->RLR = 255;  // ~500 ms
  IWDG->KR = 0xAA;  // reload
}

inline void watchdogKick(void) {
  IWDG->KR = 0xAA;
}

void main_setup(void) {
  // Serial buffer size should be increased in HardwareSerial.h/c to 128
  // Serial_begin(57600);
  Wire_setClock(400000);
  Wire_setTimeout2(500, true);
  LCD_Setup();
  GPS_Setup();
  watchdogInit();
}

static unsigned long lastLcdUpdate = 0;
unsigned long currentTime = 0;

void main_loop(void) {
  currentTime = millis();
  GPS_Loop(currentTime);
  if (currentTime - lastLcdUpdate > 400) {
    lastLcdUpdate = currentTime;
    struct GPS_Data* gpsData = GPS_get_data();
    LCD_Loop(currentTime, gpsData);
  }
  watchdogKick();
}
