# WS2812B LED strip driver for STM32

[![tests](https://github.com/zaaynn123/WS2812B-Led-Strip-Driver-for-STM32/actions/workflows/tests.yml/badge.svg)](https://github.com/zaaynn123/WS2812B-Led-Strip-Driver-for-STM32/actions/workflows/tests.yml)

A small C driver for WS2812B addressable RGB LED strips on STM32 microcontrollers, built on the STM32 HAL. It generates the strip's single-wire protocol with a **timer in PWM mode fed by DMA**, so every bit has precise hardware timing and the CPU does not toggle the pin.

## Features

- Hardware-timed signal: timer PWM with DMA, no bit-banging
- Per-LED colour and brightness, with eight preset colours
- Brightness follows a smooth curve and uses an integer table: no floating point or maths library
- Bit timing checked against the WS2812B datasheet, with a 300 µs reset that suits current WS2812B parts
- Send timeout: never hangs if the DMA does not complete
- Bounds checks on LED numbers and colours
- Strip length, timer, channel and timing set in one configuration header
- Portable across STM32 families: includes `main.h` instead of a family-specific HAL header
- Host test suite with 9 tests, run on every push by GitHub Actions

## How it works

A WS2812B reads one bit every 1.25 µs (800 kHz). A long high pulse means 1 and a short one means 0:

| Bit | High time | Datasheet |
|---|---|---|
| 1 | 0.81 µs (13 of 20 counts) | 0.80 µs ± 0.15 |
| 0 | 0.44 µs (7 of 20 counts) | 0.40 µs ± 0.15 |

The driver turns each LED's colour into 24 compare values (green, red, blue, most significant bit first) and appends 240 zero periods, which hold the line low for 300 µs so the LEDs latch the new colours. DMA then streams the buffer into the timer's compare register, one value per PWM period. When the transfer completes, the DMA interrupt calls the HAL's PWM-finished callback, which stops the DMA.

```
Application
    │
LedStripCommandHandler    preset colours and brightness levels
    │
LedStripProtocolHandler   colour and brightness state, bit encoding, DMA transfer
    │
STM32 HAL (TIM PWM + DMA)
```

```
Inc/
  ledstrip_config.h          all build-time settings
  LedStripCommandHandler.h   application API (the only header you need)
  LedStripProtocolHandler.h
Src/
  LedStripCommandHandler.c
  LedStripProtocolHandler.c
tests/                       host test suite with a stand-in HAL
```

## Adding the driver to a project

1. **Configure the timer in STM32CubeMX.** Set the channel connected to the strip's data line to *PWM Generation*. Choose the prescaler and period so that one period is 1.25 µs. For example, with a 16 MHz timer clock use prescaler 0 and counter period (ARR) 19, which gives 20 counts.
2. **Add a DMA request** for that channel: direction *Memory to Peripheral*, mode *Normal*, data width *Half Word* for both memory and peripheral.
3. **Check that the DMA stream's interrupt is enabled** in *NVIC Settings*. CubeMX enables it by default. The end-of-transfer callback comes from this interrupt.
4. **Copy the files.** Copy `Inc/*.h` into `Core/Inc` and `Src/*.c` into `Core/Src`.
5. **Check `ledstrip_config.h`.** Set `LED_MAX` to the number of LEDs, `LED_TIM` and `LED_TIM_CHANNEL` to your timer, and `LED_PWM_PERIOD` to ARR + 1.
6. **Include the API** in `main.c`: `#include "LedStripCommandHandler.h"`.

The strip runs from 5 V. Most strips accept the STM32's 3.3 V data signal over short wires. For long wires or unreliable colours, add a level shifter such as a 74AHCT125. Place a 300 to 500 Ω resistor in series with the data line.

The driver defines `HAL_TIM_PWM_PulseFinishedCallback`. If your project already has one, set `LED_DEFINE_HAL_CALLBACK` to `0` and call `LedStripPulseFinishedHandler(htim)` from your own callback.

## Usage

```c
#include "LedStripCommandHandler.h"

/* Presets: one call sets an LED and updates the strip */
LedSendColor(0, KHIGH, KRED);
LedSendColor(1, KMEDIUM, KGREEN);
LedSendColor(2, KLOW, KBLUE);

/* Any RGB colour, several LEDs, then one update */
LedStripSetLed(0, 255, 120, 0);       /* LED 0: amber */
LedStripSetBrightness(0, 30);         /* 0 (off) to 45 (full) */
LedStripSetLed(3, 0, 180, 255);
if (!LedStripSendColor())
{
    /* DMA did not finish in time: check the timer and DMA settings */
}

/* All off */
LedStripClear();
LedStripSendColor();
```

Preset colours: `KRED`, `KORANGE`, `KYELLOW`, `KGREEN`, `KBLUE`, `KINDIGO`, `KVIOLET`, `KNONE`.
Preset brightness levels: `KHIGH` (45), `KMEDIUM` (20), `KLOW` (5).

## Configuration

All settings are in `Inc/ledstrip_config.h`. Each one can also be overridden with a compiler flag such as `-DLED_MAX=60`.

| Setting | Default | Meaning |
|---|---|---|
| `LED_MAX` | `4` | Number of LEDs on the strip |
| `LED_TIM` | `htim1` | Timer handle driving the data line |
| `LED_TIM_CHANNEL` | `TIM_CHANNEL_1` | Timer channel |
| `LED_PWM_PERIOD` | `20` | Timer counts per bit (ARR + 1) |
| `LED_BIT_1` / `LED_BIT_0` | ⅔ and ⅓ of the period | Compare values for 1 and 0 bits |
| `LED_RESET_SLOTS` | `240` | Low periods after the data (300 µs) |
| `LED_SEND_TIMEOUT_MS` | `50` | Longest wait for one frame |
| `LED_DEFINE_HAL_CALLBACK` | `1` | Set to `0` to use your own timer callback |

The PWM buffer uses `2 × (24 × LED_MAX + LED_RESET_SLOTS)` bytes of RAM: 672 bytes for 4 LEDs, or 3.4 KB for 60.

## Testing

The `tests` folder builds the driver on a PC against a small stand-in for the HAL, captures the buffer handed to the DMA and decodes it bit by bit. It checks bit timing against the datasheet, the frame and reset layout, GRB bit order, brightness levels, preset colours, bounds checks, and the timeout path. The tests run with AddressSanitizer and UndefinedBehaviorSanitizer enabled.

```sh
make -C tests
```

## Limitations

- `LedStripSendColor` blocks until the frame is sent: about 30 µs per LED plus the 300 µs reset.
- One strip on one timer channel.
- RGB WS2812B only. RGBW strips such as SK6812 need 32 bits per LED.
- The PWM buffer uses 16 bits per data bit, which is simple but uses more RAM than a double-buffered design on very long strips.

## Credits

The encoding approach began from the WS2812B example published by [ControllersTech](https://controllerstech.com). It was reworked here with configurable timing, a datasheet-compliant reset, bounds checks, a send timeout and an integer brightness table. The command layer, configuration header and tests are original to this project.

## Licence

Released under the [MIT Licence](LICENSE).
