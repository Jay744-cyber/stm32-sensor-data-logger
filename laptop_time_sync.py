"""
Send the laptop's current local date/time to the STM32 over USB-UART.
Install: py -m pip install pyserial
Run:     py laptop_time_sync.py

Close PuTTY/serial monitor before running; COM8 is normally exclusive.
The STM32 firmware should already be running and receiving USART1 interrupts.
"""
import datetime
import time
import serial

PORT = "COM8"
BAUD = 115200

def main():
    with serial.Serial(PORT, BAUD, timeout=0.2, write_timeout=1) as ser:
        time.sleep(2)
        print(f"Sending laptop time to STM32 on {PORT} at {BAUD} baud.")
        while True:
            payload = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S") + "\n"
            ser.write(payload.encode("ascii"))
            ser.flush()
            deadline = time.time() + 1.0
            while time.time() < deadline:
                response = ser.readline().decode("ascii", errors="replace").strip()
                if response:
                    print(response)
                if "TIME_OK" in response:
                    print("STM32 clock synchronized.")
                    return
            time.sleep(0.2)

if __name__ == "__main__":
    try:
        main()
    except serial.SerialException as exc:
        print(f"Serial error: {exc}")
        print("Check COM8 and close other serial-monitor programs.")
    except KeyboardInterrupt:
        print("\nStopped by user.")
