# Escape Room -- Embedded Systems Project

## Team

-   Michal Ben Zimra
-   Yael Kukis

## Project Showcase

- [Watch the Hardware Demo](https://www.youtube.com/shorts/vjfywm8kVrY)
- [View the Project Portfolio (PDF)](docs/EscapeRoom_Portfolio.pdf)
- [Technical Report - Earlier Firmware (English)](docs/EscapeRoom_Project_Report.pdf)
- [Technical Report - Earlier Firmware (Hebrew)](docs/EscapeRoom_Project_Report_HE.pdf)

> The recorded demo and technical reports document an earlier firmware version. The latest enhancements require additional compilation and hardware verification.
 
## Project Overview

An Arduino-based escape room consisting of four interactive challenges. Each completed challenge reveals one digit of a four-digit code. Entering the correct final code activates a servo motor that represents the door lock.

## Hardware

-   Arduino Uno (ATmega328P)
-   LCD1602 with I2C interface (address 0x27)
-   Four push buttons and four colored LEDs
-   Four 1 kΩ LED resistors
-   IR receiver and remote control
-   HC-SR04 ultrasonic distance sensor
-   Micro servo motor
-   Breadboard and jumper wires
-   Suitable regulated 5 V power supply for the servo, with common ground

## Pin Connections

| Component | Arduino pin |
| --- | --- |
| Red button | D2 |
| Green button | D3 |
| Blue button | D4 |
| Yellow button | D5 |
| IR receiver signal | D6 |
| Ultrasonic TRIG | D7 |
| Ultrasonic ECHO | D8 |
| Servo signal | D9 |
| LED control | A2, A3, D10 |
| LCD SDA | A4 |
| LCD SCL | A5 |

Buttons connect to ground and use INPUT_PULLUP. Connect the LCD, IR receiver and ultrasonic sensor to their specified supply and ground pins. For the HC-SR04, connect the pin labeled VCC to +5 V and the pin labeled GND to ground. All grounds must be common. Power the servo according to its rated voltage and current requirements; do not power it from a GPIO pin.

The LEDs use Charlieplexing. Each LED has a series resistor. The unused control pin is configured as a high-impedance input.

| LED | Anode control | Cathode control |
| --- | --- | --- |
| Red | A2 | A3 |
| Green | A3 | A2 |
| Blue | A2 | D10 |
| Yellow | D10 | A2 |

## Software Requirements

-   Arduino IDE
-   Arduino AVR Boards package
-   Wire (included with the Arduino AVR core)
-   LiquidCrystal_I2C (compatible with init() and backlight())
-   IRremote 4.7.1
-   Servo
-   AVR atomic utilities (included with the AVR toolchain)

The exact versions of LiquidCrystal_I2C, Servo and the Arduino AVR Boards package were not recorded. The firmware uses ATmega328P-specific registers and is intended for the Arduino Uno.

## Installation

1.  Connect the components according to the pin table with power disconnected.
2.  Open `EscapeRoom/EscapeRoom.ino` in Arduino IDE. Keep all ten `.ino` files in the same folder.
3.  Install the required libraries using Library Manager.
4.  Select Arduino Uno under Tools \> Board and select the correct serial port.
5.  Verify and upload the sketch.
6.  Open Serial Monitor at 9600 baud if status messages or control commands are needed.

## How to Play

Press 0 on the remote after the welcome screen to start the 12-minute session. Each Mastermind challenge allows 15 complete guesses and retains the last 10. Rules are displayed before each challenge, and remaining attempts are shown after incorrect guesses. Running out of time or attempts ends the session with the lock closed; press 0 to restart with new challenges. The timer includes instructions and reward screens.

1.  **Color Mastermind:** Enter four colors using the buttons. Exact indicates correct colors in the correct positions; Near indicates correct colors in different positions. Use the remote arrows to browse previous attempts.
2.  **Simon:** Press 0 on the remote once to start the countdown. Watch the LED sequence and repeat it using the buttons. The sequence grows from one to five colors. New rounds start automatically. An incorrect response restarts the game from round one.
3.  **Number Mastermind:** Enter four digits using the remote. Exact and Near provide feedback. Previous attempts can be reviewed using the arrow buttons.
4.  **Distance Challenge:** Solve the randomly generated multiplication question (two integers from 1 to 6, with a product from 6 to 36 cm) and hold an object at the corresponding distance for two seconds. The allowed tolerance is 3 cm.
5.  **Final Code:** Enter the four reward digits in the order received. The servo moves to the unlocked position if the code is correct.

## Firmware Design

The firmware uses a state machine with ten states: READY, RULES, COLOR, SIMON, NUMBER, DISTANCE, FINAL_CODE, WON, REWARD and LOST. Hardware access is organized into functions for the display, LEDs, buttons, remote, servo and distance sensor.

-   GPIO controls the buttons, LEDs and ultrasonic trigger.
-   I2C communicates with the LCD.
-   UART provides status messages and control commands.
-   The Servo library generates timed control pulses for the servo.
-   A pin-change interrupt on D8 captures the rising and falling edges of the ultrasonic echo. Shared data is accessed using atomic blocks.
-   millis() and micros() manage timing without delay().
-   Button debouncing uses a 35 ms interval.
-   The distance sensor is triggered approximately every 80 ms during the distance challenge. A five-sample median reduces measurement noise.
-   Attempt history is a circular buffer of 10 entries per Mastermind game (60 bytes of record storage instead of 180). Each game permits 15 complete guesses; a correct fifteenth guess is accepted. A global non-blocking 12-minute timer ends unsuccessful sessions.
-   Missing or invalid echo measurements reset the distance hold timer and keep the lock closed.

## Source Layout

| File | Responsibility |
| --- | --- |
| `EscapeRoom.ino` | Shared definitions and state declarations |
| `A_Hardware.ino` | Hardware access |
| `B_EchoInterrupt.ino` | Echo interrupt and shared data |
| `C_DisplayHistoryRemote.ino` | Display, history and remote input |
| `D_Mastermind.ino` | Mastermind logic |
| `E_Simon.ino` | Simon logic |
| `F_Distance.ino` | Distance measurement and challenge |
| `G_GameStates.ino` | State transitions and final code |
| `H_UART.ino` | Serial commands |
| `I_MainLoop.ino` | Setup and main loop |

## Serial Commands

Open Arduino IDE's Serial Monitor at **9600 baud**, select **No line ending**, enter one command and click Send. Letter commands are case-insensitive.

| Command | Description |
| --- | --- |
| `0` | Start a new 12-minute session once the welcome screen shows `Press 0 to start`, restart after a loss, or start Simon when it is waiting for input. Ignored in other states. |
| `L` | Print the remaining session time in minutes and seconds (e.g. `Time left: 10:35`). Prints `No active game` when no session is running. |
| `?` | Print the current firmware state (e.g. `Current state: COLOR`). Useful for debugging state transitions. |
| `T` | Print the last and maximum measured button response times, the 100 ms target, and PASS/FAIL based on the maximum. Prints `No button measurement yet` if no measurement exists. |
| `R` | End the current session, close the lock, clear response-time statistics and return to the welcome screen. Press `0` when ready to begin again with new challenges. |
| `U` | Show the previous saved Mastermind guess and its Exact/Near feedback on the LCD. From the live screen, opens the latest saved guess. |
| `D` | Show the next saved Mastermind guess on the LCD; moving past the latest entry returns to the live guess screen. |

`U` and `D` work only during Color or Number Mastermind and do not consume attempts. Only the last 10 completed guesses are retained. Unsupported commands print `Invalid command`; newline characters are ignored. No command skips a challenge or enters a Mastermind guess.

## Randomized Challenges

Both Mastermind solutions and the Simon sequence are generated using the Arduino pseudo-random generator when their respective games start. Repeated colors or digits are allowed. The distance challenge generates two integers from 1 to 6 and rejects products below 6 cm. The question remains unchanged until the challenge is completed or the system is reset. Four reward digits are generated at the beginning of each session and form the final code. Leading zeros and repeated digits are allowed.

## Project Demo

The recorded video demonstrates the core functionality of an earlier firmware version. The current firmware adds randomized reward codes and multiplication questions, a 12-minute session limit, limited attempts, a smaller history buffer, and additional on-screen instructions. These enhancements are not shown in the recording.

## Verification

The earlier firmware was demonstrated on the physical Arduino setup. The latest enhancements require a new Arduino IDE build and hardware verification; no new timing or memory measurements are claimed here.

## References

-   Arduino documentation: https://docs.arduino.cc/
-   IRremote library: https://github.com/Arduino-IRremote/Arduino-IRremote
-   Servo library: https://github.com/arduino-libraries/Servo
