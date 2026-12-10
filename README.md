# STM32 Sensor Data Logger

## About the Project

This is my STM32 sensor data logger project. I am building it step by step to learn embedded systems and firmware development using the STM32F103C8T6 Blue Pill board.

The goal is to read temperature and humidity data from a DHT11 sensor, send the readings to a PC through UART, and later store the data on a MicroSD card.

## Current Progress

- Set up STM32CubeMX and STM32CubeIDE.
- Created the initial STM32 project.
- Generated the project code using STM32CubeMX.
- Made the onboard LED blink successfully.
- Configured USART1 for UART communication at 115200 baud.
- Worked through build, flashing and debugging issues.
- Connected the CP2102 USB-to-UART adapter.
- Tested UART communication between the STM32 and PC using PuTTY.
- Connected the DHT11 temperature and humidity sensor to the Blue Pill.
- Implemented sensor reading and checksum validation.
- Successfully received temperature and humidity readings through UART.

### Sample Test Output

```text
Temperature: 26°C
Humidity: 67%
```

*These are sample readings from a successful test.*

## Hardware

- STM32F103C8T6 Blue Pill
- ST-LINK V2 programmer/debugger
- CP2102 USB-to-UART adapter
- DHT11 temperature and humidity sensor
- SPI MicroSD card module (next stage)

## Software and Tools

- STM32CubeMX
- STM32CubeIDE
- Embedded C
- STM32 HAL library
- OpenOCD
- PuTTY
- Git and GitHub

## Development Roadmap

- [x] Set up the development environment
- [x] Create the STM32 project
- [x] Run the first STM32 program
- [x] Configure USART1 in STM32CubeMX
- [x] Verify UART output on the PC
- [x] Interface the DHT11 sensor
- [x] Read temperature and humidity
- [x] Send sensor readings through UART
- [ ] Interface the SPI MicroSD module
- [ ] Store sensor readings on the MicroSD card
- [ ] Test the complete data logging system

## Challenges and Learning

During the initial setup, I faced issues with project building, ST-LINK connections, debugging and flashing the firmware. I worked through these problems step by step and documented the solutions for future reference.

I also learned how to configure UART communication, connect a USB-to-UART adapter, interface a DHT11 sensor and transmit sensor readings to a PC.

## Project Status

The LED blinking stage is complete. UART communication with the PC is working, and the DHT11 sensor is successfully providing temperature and humidity readings through UART.

The next stage is to interface the SPI MicroSD module and store the sensor readings for later use.

This project is still under development. I am building it step by step to strengthen my understanding of Embedded C, STM32 peripherals, firmware development and hardware debugging.

