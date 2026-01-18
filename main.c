#include <Arduino.h>
#include <Wire.h>

#include "main.h"
#include "gps.h"
#include "lcd.h"

void main_setup(void) {
  // Serial buffer size should be increased in HardwareSerial.h/c to 128
  // Serial_begin(57600);
  Wire_setClock(400000);
  Wire_setTimeout2(500, true);
  LCD_Setup();
  GPS_Setup();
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
}
