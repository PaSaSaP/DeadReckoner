# STM8S LCD Speed GPS

GPS speed, course, time and date display on LCD 1602.

## Hardware

- **MCU**: STM8S103 (STM8 blue board)
- **Display**: 16x2 character LCD
- **GPS**: Serial NMEA input (Neo 6M)

## Power Consumption

At 12V, the power consumption of individual components is approximately:
- LCD backlight: 100 mW
- GPS module: 300 mW
- MCU (without LDO): 100 mW
- small red 5V regulator: 50 mW
- 1117 3.3V regulator: 50 mW

## Notes

- Serial buffer size increased from default 16 to 128 bytes
- Code is at capacity – no room for additional features
