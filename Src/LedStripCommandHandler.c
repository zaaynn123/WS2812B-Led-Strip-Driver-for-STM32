/**
 * @file    LedStripCommandHandler.c
 * @brief   Application-level API of the WS2812B driver.
 */
#include "LedStripCommandHandler.h"

bool LedSendColor(uint8_t ledNum, uint8_t intensity, uint8_t ledColor)
{
    return LedStripHandler(ledNum, intensity, ledColor);
}
