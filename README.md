# STM32 Sensor Data Logger

## About the Project

This is my STM32 sensor data logger project. I am building it step by step to learn embedded systems and firmware development using the STM32F103C8T6 Blue Pill board.

The plan is to read temperature and humidity data from a DHT11 sensor, send the readings through UART and later save them to a MicroSD card.

## Current Progress

- Set up STM32CubeMX and STM32CubeIDE.
- Created the initial STM32 project.
- Generated the project code using STM32CubeMX.
- Made the onboard LED blink successfully.
- Configured USART1 for UART communication at 115200 baud.
- Worked through build, flashing and debugging issues.
- Started preparing the firmware for UART testing.

UART communication with the PC and sensor data logging are still in progress.

## Hardware

- STM32F103C8T6 Blue Pill
- ST-LINK V2 programmer/debugger
- CP2102 USB-to-UART adapter
- DHT11 temperature and humidity sensor
- MicroSD card module (planned)

## Software and Tools

- STM32CubeMX
- STM32CubeIDE
- Embedded C
- STM32 HAL library
- OpenOCD
- Git and GitHub

## Development Roadmap

- [x] Set up the development environment
- [x] Run the first STM32 program
- [x] Configure UART in STM32CubeMX
- [ ] Verify UART output on the PC
- [ ] Interface the DHT11 sensor
- [ ] Read temperature and humidity
- [ ] Send sensor readings through UART
- [ ] Add MicroSD storage
- [ ] Test the complete system

## Challenges and Learning

During the initial setup, I faced issues with project building, ST-LINK connections, debugging and flashing the firmware. I worked through these problems step by step and documented the solutions so I can refer to them later.

## Project Status

The initial LED blinking stage is working. UART has been configured, and the next step is to verify communication with the PC before moving on to sensor interfacing.

This project is still under development, and I will keep updating it as I make progress.
