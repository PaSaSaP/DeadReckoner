#ifndef GPS_H_
#define GPS_H_

struct GPS_Data {
    long lastTimeUpdate;
    uint16_t course;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t day;
    uint8_t month;
    uint8_t year; // (since 2000)
    uint8_t speed_kmph_major;
    uint8_t speed_kmph_minor;
    char status_indicator;
};

void GPS_Setup(void);
void GPS_Loop(unsigned long currentTime);
struct GPS_Data* GPS_get_data(void);

#endif /* GPS_H_ */
