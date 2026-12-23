# STM32 Digital Clock with Alarm and Stopwatch

This is a digital clock I built on a Nucleo-F411RE board. It is written in C using the STM32 HAL and FreeRTOS.

## Demo video

[Watch the clock working on YouTube](PASTE_YOUTUBE_LINK_HERE)

## What it can do

- Show the time on a 4-digit display and let you set it
- Set an alarm that rings a buzzer (press any button to stop it)
- Run a stopwatch (MM:SS) on a second display
- Show the current mode and button hints on a 16x2 LCD

The LCD only updates when a button press changes something or when there is new data (for example, when the alarm starts ringing), so it is not rewritten all the time.

## How to use the clock

### Power on
The clock starts in **Clock mode** at 00:00, so set the time first. The time is reset to 00:00 after every restart. The main display shows hours and minutes with a blinking colon, and the second display shows the stopwatch at 00:00.

Button 1 moves through the modes in this order: **Clock → Set time → Set alarm → Stopwatch → Clock**.

### Setting the time
1. In Clock mode, press Button 1. The hours start blinking.
2. Press Button 2 to increase or Button 3 to decrease the value.
3. Press Button 4 to move to the minutes.
4. Adjust the minutes, then press Button 4 to save. Seconds start from 0 and you return to Clock mode.

If you press Button 1 instead, the change is not saved and you go to Set alarm.

### Setting the alarm
1. Press Button 1 until the LCD shows `Alarm: HOURS`.
2. Set the hours and press Button 4.
3. Set the minutes and press Button 4 to save.

Saving turns the alarm on. In Clock mode, the LCD shows the alarm time, and Button 4 turns the alarm on or off.

### When the alarm rings
The buzzer beeps in pairs and the LCD shows `ALARM!`. Press any button to stop it. That press only stops the alarm and does nothing else. The alarm stays on, so it rings again the next day.

### Using the stopwatch
1. Press Button 1 until the LCD shows `Mode: STOPWATCH`.
2. Press Button 2 to start, and again to pause.
3. Press Button 3 to stop and reset to 00:00.

The stopwatch keeps running if you switch to another mode. It counts up to 99:59 and then starts over.

## What I used

- **STM32 HAL:** used for GPIO, I2C, RTC, timer PWM and interrupt callbacks, with my own LCD and TM1637 drivers built on top of it
- **FreeRTOS (CMSIS-RTOS v2):** four tasks for timekeeping, display, buttons and buzzer, with different priorities
- **Interrupts:** the buttons use EXTI, with software debouncing
- **RTC:** keeps the time, clocked from the LSI
- **PWM:** TIM3 drives the buzzer at 2 kHz
- **I2C:** my driver for the LCD (PCF8574 backpack, 4-bit mode)
- **GPIO bit-banging:** my driver for the TM1637 displays
- **State machine:** switches between clock, set time, set alarm and stopwatch

## Hardware

- Nucleo-F411RE
- 2 x TM1637 4-digit displays
- 16x2 I2C LCD (address `0x27`)
- 4 push buttons and a buzzer

## Wiring

| Signal | Pin |
|---|---|
| Buttons 1-4 (to GND, internal pull-up) | PC0-PC3 |
| Clock display CLK / DIO | PA8 / PA9 |
| Stopwatch display CLK / DIO | PA10 / PA1 |
| LCD SCL / SDA | PB8 / PB9 |
| Buzzer | PA6 |

## Controls

| Mode | Button 1 | Button 2 | Button 3 | Button 4 |
|---|---|---|---|---|
| Clock | Next mode | - | - | Alarm on/off |
| Set time / alarm | Next mode | + | - | Next / save |
| Stopwatch | Next mode | Start / pause | Reset | - |

## How to run it

Import the `clock` folder into STM32CubeIDE, build it and flash it to the board.

## What I would improve

- Use queues or event flags instead of global variables shared between tasks
- Use the 32.768 kHz LSE crystal for a more accurate RTC
- Fix the LCD init sequence, because sometimes random characters show up after reset
