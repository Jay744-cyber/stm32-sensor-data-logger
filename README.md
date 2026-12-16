# STM32 Sensor Data Logger

A practical embedded-systems project using an **STM32F103C8T6 Blue Pill**, a **DHT11 temperature/humidity sensor**, and an **SPI MicroSD card**. Sensor readings are saved as CSV through FatFs. The laptop sends its local date/time to the STM32 over USART1 UART so each reading can include a calendar timestamp and weekday.

## Latest verified hardware test — 2026-12-17

The logger and laptop clock synchronization were tested on the physical board.

Observed UART output:

```text
UART time sync ready; logging can start without laptop time.
SD mount result: 0
SD init status: 0
CSV header result: 0
Sensor logging started.
DHT11 read failed; no row saved.
Temperature: 26 C, Humidity: 58%
CSV saved: 26 C, 58%
TIME_OK
STM32 clock synchronized.
```

Verified:
- [x] STM32 firmware builds successfully in STM32CubeIDE.
- [x] FatFs mounts the MicroSD card successfully (`SD mount result: 0`).
- [x] SD initialization and CSV header preparation succeed (both result `0`).
- [x] DHT11 readings are printed and valid readings are saved to the SD card.
- [x] Python time sender on Windows receives `TIME_OK`.
- [x] The CSV contains `Date,Weekday,Time,Temperature,Humidity` columns and synced calendar rows.
- [x] Each row is synced and the file is closed after writing, helping protect the data when powering down.
- [ ] Longer-duration logging and repeated reset/power-cycle tests remain to be completed.

See [the 2026-12-17 hardware test log](docs/TEST_LOG_2026-12-17.md) and [sample CSV output](examples/WEEKDAY_sample.CSV).

Occasional DHT11 read failures have been observed. The firmware skips failed readings and continues logging subsequent valid readings.

## Features

- DHT11 temperature and relative-humidity sensing.
- SPI MicroSD card access using FatFs.
- CSV logging with date, weekday, time, temperature, and humidity.
- Laptop-local time synchronization over USART1 using a CP2102 USB-to-UART adapter.
- UART diagnostic messages for SD mounting, initialization, sensor reads, and CSV writes.
- Unsynchronized uptime fallback when no valid laptop time has been received.

## CSV format

The working firmware currently uses `WEEKDAY.CSV` with this header:

```csv
Date,Weekday,Time,Temperature,Humidity
2026-12-17,Thursday,00:49:20,25 C,59%
2026-12-17,Thursday,00:49:22,25 C,59%
```

These rows are representative examples from the uploaded hardware log; values and timestamps change during operation. Rows logged before the first time sync are marked `UNSYNCED,UNKNOWN,UPTIME+...`. The MCU does not have a battery-backed RTC, so run the time-sync script after every reset or power cycle when calendar timestamps are needed.

## Hardware

- STM32F103C8T6 Blue Pill
- ST-LINK V2 (programming/debugging and board power)
- CP2102 USB-to-UART adapter
- DHT11 three-pin module
- SPI MicroSD module and MicroSD card
- Breadboard and jumper wires

### Known wiring

| Signal | Connection |
|---|---|
| DHT11 DATA | PA1 |
| CP2102 TXD | STM32 PA10 (USART1_RX) |
| CP2102 RXD | STM32 PA9 (USART1_TX) |
| CP2102 GND | STM32 GND |
| CP2102 VCC | Leave disconnected in this setup; power Blue Pill through ST-LINK |
| MicroSD CS | PA4 (as configured in firmware) |

USART1 uses **115200 baud, 8 data bits, no parity, 1 stop bit (8-N-1)**. UART TX and RX are crossed, and the CP2102 and Blue Pill share ground. Follow the actual `sd_spi.c` configuration for SPI clock/data pin wiring.

## Software

- STM32CubeMX and STM32CubeIDE
- STM32 HAL and FatFs
- Python 3
- `pyserial`
- Git and GitHub

## Run laptop time synchronization on Windows

1. Connect CP2102 TXD to PA10, RXD to PA9, and GND to GND. Leave CP2102 VCC disconnected.
2. Close PuTTY, Miniterm, or any other program using the COM port.
3. Install pyserial if required:

   ```powershell
   py -m pip install pyserial
   ```

4. Open PowerShell in the folder containing `laptop_time_sync.py` and run:

   ```powershell
   python laptop_time_sync.py
   ```

5. Confirm the output includes `TIME_OK` and `STM32 clock synchronized.`

The script currently uses `COM8` at `115200` baud. If Windows assigns a different COM port, update `PORT` in `laptop_time_sync.py`. Do not run a serial monitor and the time sender on the same COM port simultaneously.

## Repository layout

- `Core/Src/main.c` — STM32 application firmware.
- `laptop_time_sync.py` — Windows/Python laptop time sender.
- `docs/TEST_LOG_2026-12-15.md` — earlier validation notes.
- `docs/TEST_LOG_2026-12-17.md` — latest validation and result summary.
- `examples/WEEKDAY_sample.CSV` — representative CSV output.
- STM32CubeIDE/CubeMX generated files, HAL/FatFs, and SD SPI driver files — required to build the project.

## Next steps

- Run longer-duration logging tests and inspect the resulting CSV.
- Test synchronization after repeated resets and power cycles.
- Improve DHT11 startup/read-failure handling.
- Keep a backup of the known-working firmware before making further changes.
