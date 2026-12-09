# STM32 Troubleshooting Notes

These are some issues I faced while setting up my STM32 project. I wrote down the solutions so I can refer to them if the same problems happen again.

## 1. Wrong project was building

**Problem:** When I pressed Ctrl+B, the old empty project was building instead of my LED project.

**Solution:** I right-clicked on `Stage1_LED_Blink` and selected Build Project.

## 2. LED code was not working as expected

**Problem:** The LED code was not placed correctly in the main loop.

**Solution:** I placed the LED toggle and delay inside the `while` loop, using the USER CODE sections so the code stays after regeneration.

## 3. Incorrect ST-LINK connections

**Problem:** I initially connected to the wrong pins on the Blue Pill.

**Solution:** I checked the board pinout and connected SWDIO, SWCLK, GND and 3.3V correctly.

## 4. Debugging and reset errors

**Problem:** I faced errors after flashing and while starting a debug session.

**Solution:** I checked the debugger reset settings and tried software system reset.

## 5. SWD connection problems

**Problem:** The target was sometimes difficult to connect to or debug.

**Solution:** I checked that Serial Wire debugging was enabled and reduced the SWD clock speed to a setting that worked more reliably.

## 6. GDB and OpenOCD issues

**Problem:** The debugger sometimes disconnected or showed errors related to halting the target.

**Solution:** I reviewed the launch configuration and OpenOCD settings and tested the flashing process separately.

## 7. Project files not refreshing

**Problem:** Changes made outside the IDE did not always appear immediately.

**Solution:** I refreshed the project and reloaded the IDE window when needed.

## 8. Flash script execution issue

**Problem:** PowerShell blocked the flash script because of the execution policy.

**Solution:** I changed the script to a `.cmd` file to run the flashing command through Windows Command Prompt.

## Current Status

The onboard LED blinking program is working. USART1 is configured for 115200 baud, but UART output still needs to be verified on the PC. Sensor interfacing and MicroSD logging are planned for later stages.
## Latest Progress — 9 December 2026

### Hardware Assembly and Testing
- Soldered male header pins onto both sides of the STM32 Blue Pill board.
- Checked the board after soldering and confirmed that the onboard LED was blinking.
- Reconnected the ST-LINK V2 and confirmed that STM32CubeIDE/OpenOCD could detect the STM32F103C8T6.
- OpenOCD successfully identified the Cortex-M3 processor and reported 128 KiB of flash memory.
- Connected the CP2102 USB-to-UART adapter to the PC and confirmed that Windows detected it on COM8.

### Current Status
The onboard LED is working, and the ST-LINK connection is functional. UART communication with the PC has not been tested yet because female-to-female jumper wires are needed.

### Next Steps
- Connect the CP2102 to USART1.
- Verify UART output at 115200 baud.
- Interface the DHT11 temperature and humidity sensor.
- Add MicroSD data storage.
