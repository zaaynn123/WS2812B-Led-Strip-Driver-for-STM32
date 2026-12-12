/**
 * @file    LedStripCommandHandler.h
 * @brief   Application-level API of the WS2812B driver.
 *
 * This is the only header application code needs to include.
 */
#ifndef INC_LEDSTRIPCOMMANDHANDLER_H_
#define INC_LEDSTRIPCOMMANDHANDLER_H_

#include <stdbool.h>
#include <stdint.h>
#include "LedStripProtocolHandler.h"

/** Preset brightness levels (0 to LED_BRIGHTNESS_MAX) */
typedef enum
{
    KHIGH   = 45,
    KMEDIUM = 20,
    KLOW    = 5,
} brightnessLevel;

/** Preset colours */
typedef enum
{
    KRED,
    KORANGE,
    KYELLOW,
    KGREEN,
    KBLUE,
    KINDIGO,
    KVIOLET,
    KNONE,
} ledColor;

/* Earlier spelling, kept so existing application code still builds */
#define KVOILET KVIOLET

/** Set one LED (0-based) to a preset colour and brightness, then update the
 *  strip. Returns false for an unknown colour or if sending fails. */
bool LedSendColor(uint8_t ledNum, uint8_t intensity, uint8_t ledColor);

#endif /* INC_LEDSTRIPCOMMANDHANDLER_H_ */
