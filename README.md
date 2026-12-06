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
