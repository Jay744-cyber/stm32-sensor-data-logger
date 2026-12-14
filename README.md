# STM32 Sensor Data Logger

## About the Project

This is a practical embedded systems and firmware project built around the **STM32F103C8T6 Blue Pill**. It reads temperature and humidity from a DHT11 sensor, reports status over UART, and saves measurements to a MicroSD card as CSV data.

The project is being developed to practise Embedded C, STM32 HAL, GPIO, UART, SPI, FatFs file handling, and hardware debugging.

## Current Status

**Working:** DHT11 readings are being logged to a MicroSD card using SPI and FatFs. The firmware mounts the card, creates a CSV header, reads the sensor, and appends valid measurements. Sensor read failures are reported and are not saved as measurement rows.

A timestamped CSV prototype has also been tested using elapsed time since the STM32 starts. The next planned improvement is to synchronize the STM32 clock from the laptop over UART so records can include the actual date and time.

## Timestamping

Timestamps make it possible to identify when each temperature and humidity measurement was recorded.

### Current prototype: elapsed time

The current timestamp prototype records elapsed time since the microcontroller starts, for example:

```csv
Time,Temperature_C,Humidity_Percent
00:00:02,26,47
00:00:04,26,47
00:00:06,26,47
```

This is useful for measuring intervals between samples, but it is **not real calendar time**. The elapsed-time counter restarts when the STM32 is restarted or loses power.

### Planned improvement: laptop date and time

The next step is to send the laptop's current date and time to the STM32 through the **CP2102 USB-to-UART adapter**. The STM32 can use that received time as a baseline and advance it using its millisecond tick counter while logging continues.

The intended CSV format is:

```csv
Date,Time,Temperature_C,Humidity_Percent
2026-12-14,21:50:30,26,47
2026-12-14,21:50:32,26,47
```

The dates and readings above are examples of the intended format, not a claim that laptop-time synchronization has already been tested. Without a real-time clock (RTC) and backup power, the STM32 will need to receive the laptop time again after a restart or power loss. The laptop-to-STM32 time synchronization feature is **planned and not yet verified**.

## Hardware

- STM32F103C8T6 Blue Pill
- ST-LINK V2 programmer/debugger
- CP2102 USB-to-UART adapter
- DHT11 temperature and humidity sensor
- SPI MicroSD card module
- MicroSD card
- Breadboard and jumper wires

## Software and Tools

- STM32CubeMX
- STM32CubeIDE
- Embedded C
- STM32 HAL library
- FatFs file system
- SPI for MicroSD communication
- USART1 UART communication
- PuTTY for viewing serial output
- Python (planned for sending laptop date/time over serial)
- Git and GitHub

## Development Progress

- [x] Set up STM32CubeMX and STM32CubeIDE
- [x] Create the STM32 project
- [x] Blink the onboard LED
- [x] Configure USART1 for UART communication
- [x] Verify UART output on the PC using PuTTY
- [x] Interface the DHT11 sensor and read temperature/humidity with checksum validation
- [x] Print sensor readings over UART
- [x] Interface and initialize the MicroSD card over SPI
- [x] Mount the SD card using FatFs
- [x] Create the CSV header and append valid DHT11 readings
- [x] Test timestamped CSV records using elapsed time since startup
- [ ] Synchronize the STM32 timestamp with laptop date/time over UART
- [ ] Test timestamp accuracy across longer logging sessions
- [ ] Improve robustness of DHT11 startup/read-failure handling
- [ ] Add further error handling and long-duration testing

## Learning and Troubleshooting

Development has included STM32 project generation, build errors, ST-LINK flashing/debugging issues, UART setup, sensor timing, SPI communication, SD-card initialization, FatFs file operations, and timestamp formatting.

The project is documented incrementally, with hardware changes and firmware features tested step by step.

## Next Steps

1. Connect the CP2102 UART signals to the STM32 USART1 pins (TX and RX crossed, with a common ground).
2. Create a small laptop-side Python script to send the current date and time over the serial port.
3. Receive and validate the time on the STM32.
4. Write date/time, temperature, and humidity into the CSV file.
5. Test restart behaviour and longer logging sessions.

This project is under active development and is intended as a hands-on learning project for Embedded C, STM32 peripherals, firmware development, and hardware debugging.
