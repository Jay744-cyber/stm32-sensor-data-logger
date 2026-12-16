# STM32 Sensor Data Logger

## About the project

An STM32F103C8T6 Blue Pill reads temperature and humidity from a DHT11 sensor and logs readings to a MicroSD card as CSV using SPI and FatFs. Diagnostic output and laptop time synchronization use USART1 UART.

This project demonstrates Embedded C, STM32 HAL, GPIO, UART, SPI, FatFs, sensor interfacing, firmware debugging, and Python-based host communication.

## Current verified status (2026-12-15)

The timestamped logger was built successfully in STM32CubeIDE and tested on the physical board.

- [x] STM32 project builds without errors after the timestamp changes.
- [x] USART1 UART communication at 115200 baud.
- [x] Python helper sends the laptop's local date/time; STM32 replies `TIME_OK`.
- [x] DHT11 temperature/humidity readings appear over UART.
- [x] SPI MicroSD initialization and FatFs CSV writes succeed.
- [x] Verified CSV rows contain date, time, temperature, and humidity, e.g. `2026-12-15,22:30:31,25,49`.
- [x] Verified multiple timestamped records were saved to the SD card.
- [ ] Further long-duration and restart testing.

See the [hardware validation log for 2026-12-15](docs/TEST_LOG_2026-12-15.md) for the test setup, observed results, and reproduction steps.

DHT11 read failures can occasionally occur; failed readings are skipped and later valid readings continue to be logged.

## Timestamping: laptop date/time over UART

At startup, the firmware waits up to 30 seconds for a timestamp in this format:

```text
YYYY-MM-DD HH:MM:SS
```

The `laptop_time_sync.py` script sends the laptop's local date/time through a CP2102 USB-to-UART adapter. The STM32 validates the timestamp, replies `TIME_OK`, and advances the time baseline using `HAL_GetTick()` while logging.

If no valid timestamp arrives within 30 seconds, logging starts with fallback records marked `UNSYNCED` in the Date column and `UPTIME+HH:MM:SS` in the Time column. These are elapsed uptime values, not calendar timestamps. The MCU has no battery-backed RTC, so run the laptop time-sync script after each reset or power cycle when accurate date/time is required. The clock may drift slightly while running.

## CSV format

The firmware writes to `DATA_DT.CSV`:

```csv
Date,Time,Temperature_C,Humidity_Percent
2026-12-15,22:30:31,25,49
2026-12-15,22:30:33,25,47
```

These rows illustrate the format and are examples from a successful hardware test; sensor values and timestamps vary.

## Hardware

- STM32F103C8T6 Blue Pill
- ST-LINK V2 programmer/debugger (programming/debugging and board power)
- CP2102 USB-to-UART adapter
- DHT11 temperature/humidity module
- SPI MicroSD module and MicroSD card
- Breadboard and jumper wires

### UART wiring for time synchronization

USART1 is configured for **115200 baud, 8 data bits, no parity, 1 stop bit (8-N-1)**.

| CP2102 | STM32 Blue Pill |
|---|---|
| TXD | PA10 (USART1_RX) |
| RXD | PA9 (USART1_TX) |
| GND | GND |
| VCC | **Leave disconnected** for this setup; keep the board powered by ST-LINK |

TX and RX are crossed, and the CP2102 and Blue Pill must share ground. Do not connect the adapter's VCC/5 V pin for this setup.

### Other connections

- DHT11 data: PA1.
- SPI MicroSD wiring and chip-select pin must match the project's `sd_spi.c` / `sd_spi.h` configuration.

## Software

- STM32CubeMX and STM32CubeIDE
- STM32 HAL and FatFs
- Python 3
- `pyserial`
- Git and GitHub

## Run the laptop time sender (Windows)

1. Connect the CP2102 using the wiring table above.
2. Close Miniterm, PuTTY, or any other program currently using the serial port. A COM port is usually exclusive.
3. Install pyserial if needed:

   ```powershell
   py -m pip install pyserial
   ```

4. Open PowerShell or Command Prompt in the folder containing `laptop_time_sync.py`.
5. Run:

   ```powershell
   py laptop_time_sync.py
   ```

6. Wait for `TIME_OK` and `STM32 clock synchronized.`. Then close the script/allow it to exit and open a serial monitor at 115200 baud to inspect logger messages.

If the adapter uses a different COM port, change `PORT = "COM8"` in the Python script. Do not run the Python sender and a serial monitor on the same COM port simultaneously.

## Repository files

- `main.c` — STM32 application firmware, including laptop timestamp receiver and CSV logging.
- `laptop_time_sync.py` — sends the computer's local time over USB-UART.
- STM32CubeIDE project files and supporting source files — retain the generated configuration, HAL/FatFs, and SD SPI driver files needed to build the project.

## Next steps

- Test repeated resets and power cycles with a fresh time synchronization each time.
- Verify logging over a longer session.
- Improve DHT11 startup/read-failure handling and long-run robustness.
- Keep a backup of the known-working firmware before making changes.
