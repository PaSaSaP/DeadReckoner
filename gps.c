#include <Arduino.h>
#include "gps.h"

static struct GPS_Data gps_data;
static char buf[10];
static uint8_t buf_idx;

static void add_to_buf(char c) {
    if (buf_idx < sizeof(buf) - 1) {
        buf[buf_idx++] = c;
    }
    buf_idx %= sizeof(buf);
}

static enum NMEA_ParseState {
    NMEA_waitForDollar,
    NMEA_processType,
    NMEA_processTime,
    NMEA_processStatus,
    NMEA_skipLatitude,
    NMEA_skipNortingIndicator,
    NMEA_skipLongitude,
    NMEA_skipEastingIndicator,
    NMEA_processSpeed,
    NMEA_processCourse,
    NMEA_processDate,
    NMEA_skipRest,
} nmeaParseState = NMEA_waitForDollar;

static bool isPolishSummerTime() {
    // good enough for our purposes
    if (gps_data.month < 3 || gps_data.month > 10) return false;
    if (gps_data.month > 3 && gps_data.month < 10) return true;

    if (gps_data.month == 3)
        return gps_data.day >= 25;

    if (gps_data.month == 10)
        return gps_data.day < 25;

    return false;
}

// int debugVal;
// int debugVal2 = 0;
// int debugIdx = 0;

// change NAV5 stationary mode to pedestrian
static const uint8_t UbloxCommand11[43] =
    "\x06\x24\x24\x00\x01\x00\x03\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"
    "\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x52\x4e";
// turn off extra messages default messages
// NMEA GGA
static const uint8_t UbloxCommand12[15] = "\x06\x01\x08\x00\xf0\x00\x00\x00\x00\x00\x00\x00\xff\x23";
// NMEA GLL
static const uint8_t UbloxCommand13[15] = "\x06\x01\x08\x00\xf0\x01\x00\x00\x00\x00\x00\x00\x00\x2a";
// NMEA GSA
static const uint8_t UbloxCommand14[15] = "\x06\x01\x08\x00\xf0\x02\x00\x00\x00\x00\x00\x00\x01\x31";
// NMEA GSV
static const uint8_t UbloxCommand15[15] = "\x06\x01\x08\x00\xf0\x03\x00\x00\x00\x00\x00\x00\x02\x38";
// NMEA VTG
static const uint8_t UbloxCommand17[15] = "\x06\x01\x08\x00\xf0\x05\x00\x00\x00\x00\x00\x00\x04\x46";
// baud rate 57600
static const uint8_t UbloxCommand20[27] = "\x06\x00\x14\x00\x01\x00\x00\x00\xD0\x08\x00\x00\x00\xE1\x00\x00\x03\x00\x03\x00\x00\x00\x00\x00\xDA\xA9";
// save config to flash
static const uint8_t UbloxCommand21[20] = "\x06\x09\x0D\x00\x00\x00\x00\x00\xFF\xFF\x00\x00\x00\x00\x00\x00\x03\x1D\xAB";

static void write_bytes_to_serial(const uint8_t* data, size_t length) {
    for (size_t i = 0; i < length; i++) {
        Serial_write(data[i]);
    }
}

static void ublox_send_header() {
    Serial_write('\xb5'); // two bytes header
    Serial_write('\x62');
}

static void ubloxSendCmd(uint8_t const* cmd, size_t length) {
    ublox_send_header();
    write_bytes_to_serial(cmd, length);
    delay(100);
}

#define UBLOX_SEND_CMD(i) ubloxSendCmd(UbloxCommand##i, sizeof(UbloxCommand##i) - 1)

void GPS_Setup(void) {
    // Initialize GPS module here
    Serial_begin(9600);
    // battery down on neo m6 so init every time (disable all but RMC)
    UBLOX_SEND_CMD(20);
    Serial_begin(57600);
    delay(2000);
    UBLOX_SEND_CMD(11);
    UBLOX_SEND_CMD(12);
    UBLOX_SEND_CMD(13);
    UBLOX_SEND_CMD(14);
    UBLOX_SEND_CMD(15);
    UBLOX_SEND_CMD(17);
    UBLOX_SEND_CMD(21);
}

void GPS_Loop(unsigned long currentTime) {
    // if (currentTime - gps_data.lastTimeUpdate - 60 * 1000 > 0) {
    //     GPS_Setup();
    // }
    // Update GPS data here
    while (Serial_available()) {
        char c = Serial_read();
        if (nmeaParseState == NMEA_waitForDollar) {
            // buf[debugIdx++] = c;
            // debugIdx %= sizeof(buf);
        } else if (c == '$') {
            nmeaParseState = NMEA_processType;
            buf_idx = 0;
            continue;
        }
        switch (nmeaParseState) {
            case NMEA_waitForDollar:
                if (c == '$') {
                    nmeaParseState = NMEA_processType;
                    buf_idx = 0;
                }
                break;
            case NMEA_processType:
                if (c == ',') {
                    if (memcmp(buf, "GPRMC", 5) == 0) {
                        nmeaParseState = NMEA_processTime;
                    } else {
                        nmeaParseState = NMEA_skipRest;
                    }
                    buf_idx = 0;
                } else {
                    add_to_buf(c);
                }
                break;
            case NMEA_processTime:
                if (c == ',') {
                    // Parse time here if needed
                    gps_data.hour = (buf[0] - '0') * 10 + (buf[1] - '0');
                    gps_data.minute = (buf[2] - '0') * 10 + (buf[3] - '0');
                    gps_data.second = (buf[4] - '0') * 10 + (buf[5] - '0');
                    // for polish winter time
                    gps_data.hour++;
                    // and for polish summer time
                    if (gps_data.day != 0 && isPolishSummerTime()) {
                        gps_data.hour++;
                    }
                    gps_data.hour %= 24;
                    nmeaParseState = NMEA_processStatus;
                    buf_idx = 0;
                } else {
                    add_to_buf(c);
                }
                break;
            case NMEA_processStatus:
                if (c == ',') {
                    gps_data.status_indicator = buf[0];
                    if (gps_data.status_indicator == 'A') {
                        nmeaParseState = NMEA_skipLatitude; // valid data
                    } else {
                        nmeaParseState = NMEA_skipRest; // invalid data
                    }
                    buf_idx = 0;
                } else {
                    add_to_buf(c);
                }
                break;
            case NMEA_skipLatitude:
                if (c == ',') {
                    nmeaParseState = NMEA_skipNortingIndicator;
                }
                break;
            case NMEA_skipNortingIndicator:
                if (c == ',') {
                    nmeaParseState = NMEA_skipLongitude;
                }
                break;
            case NMEA_skipLongitude:
                if (c == ',') {
                    nmeaParseState = NMEA_skipEastingIndicator;
                }
                break;
            case NMEA_skipEastingIndicator:
                if (c == ',') {
                    nmeaParseState = NMEA_processSpeed;
                    buf_idx = 0;
                }
                break;
            case NMEA_processSpeed:
                if (c == ',') {
                    // gps_data.speed_kmph = (uint8_t)(atof(buf) * 1.852); // flash makes brrr
                    // gps_data.speed_kmph = (uint8_t)(atol(buf) * 1852UL / 1000000UL);
                    buf[buf_idx] = '\0';
                    // debugVal = atol(buf);
                    gps_data.speed_kmph = (atol(buf) / 539L);
                    gps_data.lastTimeUpdate = currentTime;
                    nmeaParseState = NMEA_processCourse;
                    buf_idx = 0;
                } else if (c != '.') {
                    add_to_buf(c);
                }
                break;
            case NMEA_processCourse:
                if (c == ',') {
                    // buf[buf_idx] = '\0';
                    // debugVal2 = atol(buf);
                    gps_data.course = (atol(buf));
                    nmeaParseState = NMEA_processDate;
                    buf_idx = 0;
                } else if (c == '.') {
                    add_to_buf('\0');
                } else {
                    add_to_buf(c);
                }
                break;
            case NMEA_processDate:
                if (c == ',') {
                    gps_data.day = (buf[0] - '0') * 10 + (buf[1] - '0');
                    gps_data.month = (buf[2] - '0') * 10 + (buf[3] - '0');
                    gps_data.year = (buf[4] - '0') * 10 + (buf[5] - '0');
                    nmeaParseState = NMEA_skipRest;
                } else {
                    add_to_buf(c);
                }
                break;
            case NMEA_skipRest:
                nmeaParseState = NMEA_waitForDollar;
                break;
            }
        }
}

struct GPS_Data* GPS_get_data(void) {
    return &gps_data;
}
