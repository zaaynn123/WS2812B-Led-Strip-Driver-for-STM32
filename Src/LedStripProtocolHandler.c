/**
 * @file    LedStripProtocolHandler.c
 * @brief   WS2812B one-wire protocol generated with timer PWM and DMA.
 *
 * Each data bit is one PWM period of 1.25 us. A long high pulse is a 1 and a
 * short high pulse is a 0. The duty cycle of every bit is written into a
 * buffer, and DMA feeds the buffer into the timer's compare register.
 *
 * Based on the WS2812B example by ControllersTech (controllerstech.com),
 * reworked with configurable timing, bounds checks, a send timeout and an
 * integer brightness table.
 */
#include "LedStripProtocolHandler.h"

typedef struct
{
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t brightness;
} LedState;

static LedState Leds[LED_MAX];
static uint16_t PwmData[LED_PWM_BUFFER_LEN];
static volatile bool DataSentFlag = false;
static bool Initialised           = false;

/* Preset colours, in the order of the ledColor enum */
static const uint8_t ColorChannel[][3] = {
    {255, 0, 0},   /* KRED */
    {255, 100, 0}, /* KORANGE */
    {255, 200, 0}, /* KYELLOW */
    {0, 255, 0},   /* KGREEN */
    {0, 0, 255},   /* KBLUE */
    {75, 0, 130},  /* KINDIGO */
    {148, 0, 211}, /* KVIOLET */
    {0, 0, 0},     /* KNONE */
};
#define COLOR_COUNT (sizeof(ColorChannel) / sizeof(ColorChannel[0]))

/* round(256 * tan(level degrees)) for level 0..45: the brightness curve of
 * the original driver, without floating point or the maths library. */
static const uint16_t BrightnessScale[LED_BRIGHTNESS_MAX + 1U] = {
    0,   4,   9,   13,  18,  22,  27,  31,  36,  41,  45,  50,  54,  59,  64,  69,  73,  78,  83,  88,  93,  98,  103,
    109, 114, 119, 125, 130, 136, 142, 148, 154, 160, 166, 173, 179, 186, 193, 200, 207, 215, 223, 231, 239, 247, 256};

static void LedStripInit(void)
{
    for (uint16_t i = 0; i < LED_MAX; i++)
    {
        Leds[i].brightness = LED_BRIGHTNESS_MAX;
    }
    Initialised = true;
}

static uint8_t scale(uint8_t value, uint8_t brightness)
{
    return (uint8_t)(((uint32_t)value * BrightnessScale[brightness]) >> 8);
}

void LedStripSetLed(uint8_t ledNum, uint8_t red, uint8_t green, uint8_t blue)
{
    if (!Initialised)
    {
        LedStripInit();
    }
    if (ledNum >= LED_MAX)
    {
        return;
    }
    Leds[ledNum].red   = red;
    Leds[ledNum].green = green;
    Leds[ledNum].blue  = blue;
}

void LedStripSetBrightness(uint8_t ledNum, uint8_t brightness)
{
    if (!Initialised)
    {
        LedStripInit();
    }
    if (ledNum >= LED_MAX)
    {
        return;
    }
    Leds[ledNum].brightness = (brightness > LED_BRIGHTNESS_MAX) ? (uint8_t)LED_BRIGHTNESS_MAX : brightness;
}

void LedStripClear(void)
{
    for (uint16_t i = 0; i < LED_MAX; i++)
    {
        LedStripSetLed((uint8_t)i, 0, 0, 0);
    }
}

bool LedStripSendColor(void)
{
    if (!Initialised)
    {
        LedStripInit();
    }

    uint32_t indx = 0;

    for (uint16_t led = 0; led < LED_MAX; led++)
    {
        uint8_t b = Leds[led].brightness;

        /* WS2812B expects green, red, blue, most significant bit first */
        uint32_t color = ((uint32_t)scale(Leds[led].green, b) << 16) | ((uint32_t)scale(Leds[led].red, b) << 8) |
                         (uint32_t)scale(Leds[led].blue, b);

        for (int8_t bit = 23; bit >= 0; bit--)
        {
            PwmData[indx++] = (uint16_t)((color & (1UL << bit)) ? LED_BIT_1 : LED_BIT_0);
        }
    }

    /* Hold the line low long enough for the LEDs to latch the data */
    for (uint16_t i = 0; i < LED_RESET_SLOTS; i++)
    {
        PwmData[indx++] = 0;
    }

    DataSentFlag = false;
    if (HAL_TIM_PWM_Start_DMA(&LED_TIM, LED_TIM_CHANNEL, (uint32_t *)PwmData, (uint16_t)indx) != HAL_OK)
    {
        return false;
    }

    uint32_t start = HAL_GetTick();
    while (!DataSentFlag)
    {
        if ((HAL_GetTick() - start) > LED_SEND_TIMEOUT_MS)
        {
            HAL_TIM_PWM_Stop_DMA(&LED_TIM, LED_TIM_CHANNEL);
            return false;
        }
    }
    return true;
}

bool LedStripHandler(uint8_t ledNum, uint8_t intensity, uint8_t ledColor)
{
    if (ledColor >= COLOR_COUNT)
    {
        return false;
    }
    const uint8_t *color = ColorChannel[ledColor];
    LedStripSetLed(ledNum, color[0], color[1], color[2]);
    LedStripSetBrightness(ledNum, intensity);
    return LedStripSendColor();
}

/* Called when the DMA has fed the whole buffer to the timer */
void LedStripPulseFinishedHandler(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != LED_TIM.Instance)
    {
        return;
    }
    HAL_TIM_PWM_Stop_DMA(&LED_TIM, LED_TIM_CHANNEL);
    DataSentFlag = true;
}

#if LED_DEFINE_HAL_CALLBACK
void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
    LedStripPulseFinishedHandler(htim);
}
#endif

const uint16_t *LedStripGetPwmBuffer(void)
{
    return PwmData;
}
