# Energy-Saving Light Timer

An SEH500 microprocessors project built with C and GNU ARM assembly on the NXP FRDM-K66F. The onboard red LED represents a room light. Press **SW2** to turn it on. The timer turns it off automatically, and another press while the LED is on restarts the countdown.

## Build and run

1. Install MCUXpresso IDE and the FRDM-K66F SDK.
2. Import the repository folder into MCUXpresso as an existing project and select `SEH500_Project`.
3. Connect the board to your computer using its debug USB port.
4. Build the project, start **Debug**, then click **Resume** with SW2 released.
5. Open a serial terminal on the board's USB serial port at **115200 baud, 8 data bits, no parity, 1 stop bit**. The port name varies by computer.

## Serial commands

Type each command in uppercase and press **Enter**. The timeout defaults to **10 seconds** at startup.

| Command | What it does |
| --- | --- |
| `STATUS` | Shows whether the LED is on, the remaining countdown, and cumulative LED on-time since startup. |
| `SET 5` | Sets a 5-second timeout for the next SW2 press. An active countdown keeps its current timeout until it ends or SW2 is pressed again. |

`SET` accepts whole numbers from **1 to 60**. An invalid value leaves the configured timeout as it was.

## How it works

- [Main firmware](source/MK66F18_Project.c) reads SW2, drives the red LED, and handles two-way UART. The PIT Channel 0 interrupt increments the tick counter once per second.
- [Assembly routines](source/light_timer.s) start and restart the countdown, check expiration, calculate remaining and cumulative on-time, and validate the value sent with `SET`.
- [Peripheral configuration](board/peripherals.c) contains the generated MCUXpresso initialization for the PIT.

## Quick demo

1. Send `SET 5`, then send `STATUS` while the LED is off and note the cumulative total.
2. Press and release SW2. Wait about two seconds, then press and release it again.
3. Wait for automatic shutoff and send `STATUS` again. In one board test, the cumulative total went from **25 s to 32 s**, an increase of **7 s**. Timing is reported in one-second ticks.
4. Send `SET 61`. The board should reject it. Press SW2 once more and check that the LED still shuts off after about five seconds.

Automatic shutoff demonstrates how a timer can limit unnecessary lighting use, supporting the project's connection to **UN Sustainable Development Goal 7**. The prototype tracks LED on-time. Estimating electricity savings would require power measurements and a baseline.

## Project Information

- Course: SEH500 - Microprocessors and Computer Architecture
- Institution: Seneca Polytechnic
- Semester: Fall 2026
- Project Members: Faiz Ahmed and Tewodros Abisso
- Development Board: NXP FRDM-K66F
- Processor: ARM Cortex-M4
- Programming Languages: C and GNU ARM Assembly
- Sustainable Development Goal: SDG 7 - Affordable and Clean Energy

## Technical Requirements

| Requirement | Implementation |
| --- | --- |
| ARM Cortex-M4 processor | FRDM-K66F development board |
| GNU ARM Assembly | 117 assembly instruction lines across seven functions |
| Interrupt | PIT Channel 0 timer interrupt |
| Peripheral 1 | Onboard red LED |
| Peripheral 2 | Onboard SW2 button |
| Peripheral 3 | Two-way UART communication |
| Source code documentation | Comments in C and assembly files |

## Assembly Functions

| Function | Purpose |
| --- | --- |
| light_timer_remaining | Calculates the remaining countdown time. |
| light_timer_total_on | Calculates the total LED on-time. |
| light_timer_start | Starts or restarts the countdown. |
| light_timer_expire | Checks timer expiration and updates the light state. |
| light_timer_parse_timeout | Converts and validates the timeout entered through UART. |
| light_timer_collect_command | Collects incoming UART characters into a command buffer. |
| light_timer_command_kind | Identifies STATUS and SET commands. |

## System Limitations

- The timer measures time using one-second ticks.
- The onboard LED represents a room light rather than an actual household lighting system.
- The system measures lighting duration, not electrical energy consumption.
- The accumulated LED on-time is reset when the board restarts.
- The button is monitored using polling.

## Future Improvements

- Add a motion sensor to detect room occupancy.
- Add button debouncing.
- Improve timer resolution.
- Store lighting usage data in non-volatile memory.
- Measure electrical energy consumption using suitable external hardware.

## References

- United Nations, Sustainable Development Goal 7:
  https://sdgs.un.org/goals/goal7
- NXP MCUXpresso SDK:
  https://mcuxpresso.nxp.com/
- NXP FRDM-K66F development board and SDK documentation included with the development environment.

## AI Assistance

ChatGPT was used to review the repository, count assembly
instructions, and assist with README documentation and a
source-code comment correction.
