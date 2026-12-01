#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "lcd.h"
#include "gps.h"

#define LCD_ADDR 0x27

LiquidCrystal_I2C(lcd, LCD_ADDR, 16, 2);

// static char const* AppName = "Dead Reckoner v1";
void LCD_Setup(void) {
	// initialize the LCD
	lcd_begin();

	lcd_backlight();
	// lcd_print_s(AppName);
	// delay(1000);
}

static const char* dirs[] = {
    "N","NNE","NE","ENE",
    "E","ESE","SE","SSE",
    "S","SSW","SW","WSW",
    "W","WNW","NW","NNW"
};

const char* course_to_text(uint16_t deg) {
    uint8_t idx = (deg + 11) / 22;
    return dirs[idx & 0x0F];
}

void LCD_Loop(unsigned long currentTime, struct GPS_Data* gpsData) {
	lcd_clear();
	lcd_setCursor(gpsData->speed_kmph_major < 10 ? 1 : 0, 0);
	if (currentTime - gpsData->lastTimeUpdate > 5000 || gpsData->status_indicator != 'A') {
		for (int i = 0; i < 5; i++) {
			lcd_print_c('=');
		}
	} else {
		lcd_print_i(gpsData->speed_kmph_major);
		lcd_print_c('.');
		lcd_print_i(gpsData->speed_kmph_minor);
		lcd_print_s(" km/h");
		lcd_setCursor(10, 0);
		lcd_print_s(course_to_text(gpsData->course));
		lcd_setCursor(13, 0);
		if (gpsData->course < 100) {
			lcd_print_c(' ');
		}
		if (gpsData->course < 10) {
			lcd_print_c(' ');
		}
		lcd_print_i(gpsData->course);
	}

	lcd_setCursor(0, 1);
	lcd_print_c('2');
	lcd_print_c('0');
	if (gpsData->year < 10) {
		lcd_print_c('0');
	}
	lcd_print_i(gpsData->year);
	lcd_print_c('-');
	if (gpsData->month < 10) {
		lcd_print_c('0');
	}
	lcd_print_i(gpsData->month);
	lcd_print_c('-');
	if (gpsData->day < 10) {
		lcd_print_c('0');
	}
	lcd_print_i(gpsData->day);
	lcd_print_c(' ');
	if (gpsData->hour < 10) {
		lcd_print_c('0');
	}
	lcd_print_i(gpsData->hour);
	lcd_print_c(gpsData->second % 2 == 0 ? ':' : ' ');
	if (gpsData->minute < 10) {
		lcd_print_c('0');
	}
	lcd_print_i(gpsData->minute);
	// too low space to show seconds
	// lcd_print_c(':');
	// if (gpsData->second < 10) {
	// 	lcd_print_c('0');
	// }
	// lcd_print_i(gpsData->second);

// extern int debugVal;
// extern int debugVal2;
// extern int debugIdx;
// extern char buf[10];
// 	lcd_setCursor(0, 2);
// 	lcd_print_s("DBG:");
// 	lcd_print_i(debugVal);
// 	lcd_print_c(',');
// 	lcd_print_i(debugVal2);
// 	lcd_print_c(',');
// 	lcd_print_i(debugIdx);
// 	lcd_setCursor(0, 3);
// 	lcd_print_s(buf);
}
