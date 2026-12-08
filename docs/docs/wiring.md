# STM32 Wiring Notes

## 1. ST-LINK V2 to Blue Pill

The ST-LINK is used to flash and debug the STM32F103C8T6 board through the SWD interface.

| ST-LINK V2 | Blue Pill |
|---|---|
| SWDIO | SWDIO (PA13) |
| SWCLK | SWCLK (PA14) |
| GND | GND |
| 3.3V | 3.3V |

Make sure the wiring matches the pin labels on the board. Check the connections before powering the setup.

## 2. UART Configuration

USART1 is configured in STM32CubeMX with these settings:

- TX: PA9
- RX: PA10
- Baud rate: 115200
- Data bits: 8
- Parity: None
- Stop bits: 1

The CP2102 USB-to-UART adapter will be used to check UART output on the computer.

UART wiring and PC output still need to be tested.

## 3. Planned Sensor Connections

The DHT11 sensor and MicroSD module will be connected in later stages. Their final pin connections will be documented after the hardware setup is completed.

## Note

This document describes the current setup and planned connections. I will update it as the project progresses.
