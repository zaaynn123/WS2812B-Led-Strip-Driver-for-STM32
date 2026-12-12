/**
 * @file    ledstrip_config.h
 * @brief   Build-time settings for the WS2812B driver.
 *
 * Every setting can be overridden from the compiler command line
 * (for example -DLED_MAX=60) or by editing the defaults below.
 */
#ifndef INC_LEDSTRIP_CONFIG_H_
#define INC_LEDSTRIP_CONFIG_H_

#include "main.h" /* STM32CubeMX header: pulls in the HAL for any STM32 family */

/** Number of LEDs on the strip. */
#ifndef LED_MAX
#define LED_MAX 4U
#endif

/** Timer handle and channel that drive the strip's data line (PWM + DMA). */
#ifndef LED_TIM
#define LED_TIM htim1
#endif
#ifndef LED_TIM_CHANNEL
#define LED_TIM_CHANNEL TIM_CHANNEL_1
#endif
extern TIM_HandleTypeDef LED_TIM;

/**
 * Timer period in counts, i.e. ARR + 1. One period is one data bit and must
 * last 1.25 us (800 kHz), so LED_PWM_PERIOD = timer clock / 800 kHz.
 * The default of 20 matches a 16 MHz timer clock with ARR = 19.
 */
#ifndef LED_PWM_PERIOD
#define LED_PWM_PERIOD 20U
#endif

/** Compare values for a 1 bit (about 2/3 high) and a 0 bit (about 1/3 high).
 *  With the default period: 1 = 0.81 us high, 0 = 0.44 us high. */
#ifndef LED_BIT_1
#define LED_BIT_1 ((2U * LED_PWM_PERIOD + 1U) / 3U)
#endif
#ifndef LED_BIT_0
#define LED_BIT_0 ((LED_PWM_PERIOD + 1U) / 3U)
#endif

/**
 * Low bit periods sent after the data to latch it. Newer WS2812B parts need
 * at least 280 us; 240 periods of 1.25 us give 300 us.
 */
#ifndef LED_RESET_SLOTS
#define LED_RESET_SLOTS 240U
#endif

/** Longest time to wait for one frame to finish, in milliseconds. */
#ifndef LED_SEND_TIMEOUT_MS
#define LED_SEND_TIMEOUT_MS 50U
#endif

/** Define as 0 if your project already implements
 *  HAL_TIM_PWM_PulseFinishedCallback; then call LedStripPulseFinishedHandler()
 *  from your own callback. */
#ifndef LED_DEFINE_HAL_CALLBACK
#define LED_DEFINE_HAL_CALLBACK 1
#endif

#endif /* INC_LEDSTRIP_CONFIG_H_ */
