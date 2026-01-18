#ifndef LCD_H_
#define LCD_H_

struct GPS_Data;

void LCD_Setup(void);
void LCD_Loop(unsigned long currentTime, struct GPS_Data* gpsData);

#endif /* LCD_H_ */
