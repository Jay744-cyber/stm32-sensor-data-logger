# STM32 Sensor Data Logger

## About the Project

This project is a step-by-step embedded systems and firmware development project built around the **STM32F103C8T6 Blue Pill**. It reads temperature and humidity from a DHT11 sensor, prints the readings over UART, and saves them to a MicroSD card as a CSV file.

The project is being developed to practise Embedded C, STM32 HAL, GPIO, UART, SPI, FatFs file handling, and hardware debugging.

## Current Status

**Working: DHT11 sensor readings are being logged to `DATA.CSV` on the MicroSD card.**

The firmware successfully mounts the card, initializes the SD interface, creates the CSV header when the file is empty, reads the DHT11, and appends valid readings. Sensor read failures are reported over UART and are not written as data rows.

### Verified UART Output

```text
STM32 Sensor Data Logger
SD mount result: 0
SD init status: 0
CSV header result: 0
Sensor logging started.
Temperature: 28 C, Humidity: 60%
CSV saved: 28 C, 60%
Temperature: 28 C, Humidity: 59%
CSV saved: 28 C, 59%
```

The values above are example readings from a successful run. The actual readings depend on the environment. An occasional initial `DHT11 read failed` message was observed, followed by successful readings.

### Example CSV Data

```csv
Temperature_C,Humidity_percent
28,59
28,60
28,59
```

Earlier SD-card write tests left some `TEST,0` rows in the existing file. These are old test records, not DHT11 measurements.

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
- Git and GitHub

## Development Progress

- [x] Set up STM32CubeMX and STM32CubeIDE
- [x] Create the STM32 project
- [x] Blink the onboard LED
- [x] Configure USART1 for UART communication
- [x] Verify UART output on the PC using PuTTY
- [x] Interface the DHT11 sensor
- [x] Read temperature and humidity with checksum validation
- [x] Print sensor readings over UART
- [x] Interface and initialize the MicroSD card over SPI
- [x] Mount the MicroSD card using FatFs
- [x] Create the CSV header
- [x] Append valid DHT11 readings to `DATA.CSV`
- [x] Verify repeated readings and successful CSV writes
- [ ] Improve robustness of DHT11 startup/read-failure handling
- [ ] Clean up old `TEST,0` rows from the CSV file
- [ ] Add further error handling and long-duration testing

## Learning and Troubleshooting

During development, I worked through STM32 project generation, build errors, ST-LINK flashing/debugging issues, UART setup, sensor timing, SPI communication, SD-card initialization, and FatFs file operations.

I am documenting the project as it progresses and testing each stage on the hardware.

## Next Steps

- Run longer logging tests and confirm the CSV remains valid.
- Improve sensor startup reliability if needed.
- Keep the wiring and firmware changes incremental so working functionality is preserved.

This project is under active development and is intended as a practical learning project for Embedded C, STM32 peripherals, firmware development, and hardware debugging.
