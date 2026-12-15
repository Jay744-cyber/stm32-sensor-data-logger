# STM32 Sensor Data Logger

## About the Project

This embedded firmware project uses an **STM32F103C8T6 Blue Pill** to read temperature and humidity from a DHT11 sensor, print diagnostics over UART, and save valid measurements to a MicroSD card using SPI and FatFs.

It is a hands-on project for Embedded C, STM32 HAL, GPIO, UART, SPI, FatFs, and firmware debugging.

## Timestamping: laptop date and time over UART

The firmware now includes a laptop-time synchronization path. At startup, the STM32 waits for a timestamp sent over USART1 in this format:

```text
YYYY-MM-DD HH:MM:SS
```

The laptop helper script `laptop_time_sync.py` sends the computer's local date/time through a CP2102 USB-to-UART adapter. The STM32 validates the date/time, replies `TIME_OK`, then advances the baseline using `HAL_GetTick()` while the logger runs.

**Important:** These timestamp changes have been committed but have not yet been compiled or verified on the physical board. Build and test them in STM32CubeIDE before relying on the output.

### Intended CSV format

The timestamp firmware writes to `DATA_DT.CSV`:

```csv
Date,Time,Temperature_C,Humidity_Percent
2026-12-15,21:45:02,26,47
2026-12-15,21:45:04,26,47
```

The sample records above illustrate the format only. The STM32 uses its millisecond tick counter after synchronization; it does not have a battery-backed real-time clock. Re-send the laptop time after every MCU restart or power loss. Time accuracy can drift slightly with the MCU clock.

## Hardware

- STM32F103C8T6 Blue Pill
- ST-LINK V2 programmer/debugger (used to power/program the board)
- CP2102 USB-to-UART adapter
- DHT11 temperature/humidity module
- SPI MicroSD module and MicroSD card
- Breadboard and jumper wires

### UART wiring for time synchronization

Use USART1 at **115200 baud, 8-N-1**:

| CP2102 | STM32 Blue Pill |
|---|---|
| TXD | PA10 (USART1_RX) |
| RXD | PA9 (USART1_TX) |
| GND | GND |
| VCC | **Leave disconnected**; keep the board powered by ST-LINK |

TX and RX are crossed. The CP2102 and Blue Pill must share ground. Do not connect the adapter's 5 V/VCC pin for this setup.

## Software

- STM32CubeMX and STM32CubeIDE
- STM32 HAL and FatFs
- Python 3
- `pyserial` Python package
- Git and GitHub

## Run the laptop time sender

1. Connect the CP2102 using the wiring table above.
2. Close PuTTY or any other program currently using COM8.
3. Install pyserial in Windows Terminal or Command Prompt:

   ```powershell
   py -m pip install pyserial
   ```

4. Run the script from the folder containing it:

   ```powershell
   py laptop_time_sync.py
   ```

5. Build and flash the updated firmware. Start the script when the STM32 is waiting for the laptop clock. The script repeats the timestamp until the firmware replies `TIME_OK`.

If your adapter uses a different COM port, edit `PORT = "COM8"` in the Python script. A serial port normally cannot be open in PuTTY and Python at the same time.

## Current development status

- [x] STM32 project setup and onboard LED blink
- [x] USART1 UART output
- [x] DHT11 read with checksum validation
- [x] SPI MicroSD initialization
- [x] FatFs mount and CSV append of valid readings
- [x] Add laptop-time receiver and calendar timestamp formatting in source
- [x] Add Python laptop-time sender
- [ ] Compile the new timestamp firmware in STM32CubeIDE
- [ ] Verify UART time handshake and `TIME_OK` on hardware
- [ ] Verify `DATA_DT.CSV` contains date/time and valid sensor rows
- [ ] Test restart behaviour and longer logging sessions
- [ ] Improve DHT11 startup/read-failure handling and long-run robustness

This project is under active development. Treat the laptop-clock feature as **not yet hardware-tested** until the build and test checklist above is complete.
