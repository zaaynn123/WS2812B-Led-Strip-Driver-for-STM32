/**
 * @file    LedStripProtocolHandler.h
 * @brief   WS2812B one-wire protocol generated with timer PWM and DMA.
 */
#ifndef INC_LEDSTRIPPROTOCOLHANDLER_H_
#define INC_LEDSTRIPPROTOCOLHANDLER_H_

#include <stdbool.h>
#include <stdint.h>
#include "ledstrip_config.h"

/** Highest brightness level. Levels follow a tangent curve, which looks
 *  smoother to the eye than a straight line. */
#define LED_BRIGHTNESS_MAX 45U

/** Number of PWM values in one frame: 24 bits per LED plus the reset. */
#define LED_PWM_BUFFER_LEN (24U * LED_MAX + LED_RESET_SLOTS)

/** Set the colour of one LED (0-based). Takes effect on the next send. */
void LedStripSetLed(uint8_t ledNum, uint8_t red, uint8_t green, uint8_t blue);

/** Set the brightness of one LED, 0 (off) to LED_BRIGHTNESS_MAX (full).
 *  Every LED starts at full brightness. */
void LedStripSetBrightness(uint8_t ledNum, uint8_t brightness);

/** Turn every LED off. Takes effect on the next send. */
void LedStripClear(void);

/** Send the colours of all LEDs to the strip. Blocks until the frame has
 *  been sent; returns false if the DMA does not finish in time. */
bool LedStripSendColor(void);

/** Set one LED to a preset colour and brightness, then send the strip. */
bool LedStripHandler(uint8_t ledNum, uint8_t intensity, uint8_t ledColor);

/** Call from HAL_TIM_PWM_PulseFinishedCallback if you define it yourself. */
void LedStripPulseFinishedHandler(TIM_HandleTypeDef *htim);

/** The PWM values of the last frame, for debugging and tests. */
const uint16_t *LedStripGetPwmBuffer(void);

#endif /* INC_LEDSTRIPPROTOCOLHANDLER_H_ */
