/**
 * Host-side tests for the WS2812B driver.
 *
 * The HAL is replaced by stubs that capture the PWM buffer handed to the DMA,
 * so each test checks the exact bit pattern that would reach the strip.
 * Build and run with:  make -C tests
 */
#include <stdio.h>
#include <string.h>
#include "LedStripCommandHandler.h"

/* ---------------------------------------------------------------------------
 * HAL stubs
 * ------------------------------------------------------------------------- */

static int tim1_regs, tim2_regs;
TIM_HandleTypeDef htim1        = {&tim1_regs};
static TIM_HandleTypeDef htim2 = {&tim2_regs};

static int start_calls, stop_calls;
static uint16_t sent_len;
static TIM_HandleTypeDef *finish_with = &htim1; /* which timer "finishes"; NULL = never */
static uint32_t fake_tick;

HAL_StatusTypeDef HAL_TIM_PWM_Start_DMA(TIM_HandleTypeDef *htim, uint32_t Channel, const uint32_t *pData,
                                        uint16_t Length)
{
    (void)htim;
    (void)Channel;
    (void)pData;
    start_calls++;
    sent_len = Length;
    if (finish_with != NULL)
    {
        HAL_TIM_PWM_PulseFinishedCallback(finish_with); /* DMA completes at once */
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_PWM_Stop_DMA(TIM_HandleTypeDef *htim, uint32_t Channel)
{
    (void)htim;
    (void)Channel;
    stop_calls++;
    return HAL_OK;
}

uint32_t HAL_GetTick(void)
{
    return fake_tick += 1; /* 1 ms per call */
}

/* ---------------------------------------------------------------------------
 * Test helpers
 * ------------------------------------------------------------------------- */

static int failures;
static int checks;

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        checks++;                                                                                                      \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            failures++;                                                                                                \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                   \
        }                                                                                                              \
    } while (0)

/* Decode the 24-bit GRB value that LED @p led was sent */
static uint32_t sent_grb(uint8_t led)
{
    const uint16_t *pwm = LedStripGetPwmBuffer();
    uint32_t value      = 0;
    for (int i = 0; i < 24; i++)
    {
        value = (value << 1) | (pwm[led * 24 + i] == LED_BIT_1 ? 1U : 0U);
    }
    return value;
}

static int all_bits_valid(void)
{
    const uint16_t *pwm = LedStripGetPwmBuffer();
    for (unsigned i = 0; i < 24U * LED_MAX; i++)
    {
        if (pwm[i] != LED_BIT_1 && pwm[i] != LED_BIT_0)
        {
            return 0;
        }
    }
    return 1;
}

static void reset_strip(void)
{
    LedStripClear();
    for (uint8_t i = 0; i < LED_MAX; i++)
    {
        LedStripSetBrightness(i, LED_BRIGHTNESS_MAX);
    }
    finish_with = &htim1;
    start_calls = stop_calls = 0;
}

/* ---------------------------------------------------------------------------
 * Tests
 * ------------------------------------------------------------------------- */

static void test_bit_timing_meets_datasheet(void)
{
    /* Default period 20 at a 16 MHz timer clock: 62.5 ns per count.
     * WS2812B datasheet: T0H 0.40 us and T1H 0.80 us, each +/- 150 ns. */
    const double ns_per_count = 1e9 / 16e6;
    double t1h                = LED_BIT_1 * ns_per_count;
    double t0h                = LED_BIT_0 * ns_per_count;
    CHECK(LED_PWM_PERIOD * ns_per_count == 1250.0);
    CHECK(t1h >= 650.0 && t1h <= 950.0);
    CHECK(t0h >= 250.0 && t0h <= 550.0);

    /* Reset low time: at least 280 us for current WS2812B parts */
    CHECK(LED_RESET_SLOTS * 1.25 >= 280.0);
}

static void test_frame_layout(void)
{
    reset_strip();
    CHECK(LedStripSendColor());
    CHECK(start_calls == 1);
    CHECK(sent_len == 24U * LED_MAX + LED_RESET_SLOTS);
    CHECK(all_bits_valid());

    const uint16_t *pwm = LedStripGetPwmBuffer();
    int reset_ok        = 1;
    for (unsigned i = 24U * LED_MAX; i < sent_len; i++)
    {
        reset_ok &= (pwm[i] == 0);
    }
    CHECK(reset_ok);
}

static void test_colour_order_is_grb_msb_first(void)
{
    reset_strip();
    LedStripSetLed(0, 0xFF, 0x00, 0x00); /* red */
    LedStripSetLed(1, 0x00, 0xFF, 0x00); /* green */
    LedStripSetLed(2, 0x00, 0x00, 0xFF); /* blue */
    LedStripSetLed(3, 0x81, 0x42, 0x24); /* mixed, checks bit order */
    CHECK(LedStripSendColor());
    CHECK(sent_grb(0) == 0x00FF00);
    CHECK(sent_grb(1) == 0xFF0000);
    CHECK(sent_grb(2) == 0x0000FF);
    CHECK(sent_grb(3) == 0x428124);
}

static void test_set_led_works_without_brightness_call(void)
{
    /* The old driver sent nothing until LedStripSetBrightness was also called */
    reset_strip();
    LedStripSetLed(1, 10, 20, 30);
    CHECK(LedStripSendColor());
    CHECK(sent_grb(1) == 0x140A1E);
}

static void test_brightness(void)
{
    reset_strip();
    LedStripSetLed(0, 255, 255, 255);
    LedStripSetLed(1, 255, 255, 255);
    LedStripSetLed(2, 255, 255, 255);
    LedStripSetBrightness(0, 0);
    LedStripSetBrightness(1, 20);  /* 255 * round(256 * tan 20 deg) / 256 = 92 */
    LedStripSetBrightness(2, 200); /* clamped to full */
    CHECK(LedStripSendColor());
    CHECK(sent_grb(0) == 0x000000);
    CHECK(sent_grb(1) == 0x5C5C5C);
    CHECK(sent_grb(2) == 0xFFFFFF);
}

static void test_presets(void)
{
    reset_strip();
    CHECK(LedSendColor(0, KHIGH, KVIOLET));
    CHECK(sent_grb(0) == ((0U << 16) | (148U << 8) | 211U)); /* violet: G 0, R 148, B 211 */

    CHECK(LedSendColor(1, KHIGH, KORANGE));
    CHECK(sent_grb(1) == ((100U << 16) | (255U << 8) | 0U));

    CHECK(LedSendColor(1, KHIGH, KNONE));
    CHECK(sent_grb(1) == 0);

    /* Old spelling still works */
    CHECK(KVOILET == KVIOLET);
}

static void test_out_of_range_inputs(void)
{
    reset_strip();
    LedStripSetLed(LED_MAX, 1, 2, 3); /* ignored, no overflow */
    LedStripSetLed(255, 1, 2, 3);
    LedStripSetBrightness(LED_MAX, 10);
    CHECK(LedStripSendColor());
    CHECK(all_bits_valid());

    start_calls = 0;
    CHECK(!LedSendColor(0, KHIGH, 8)); /* unknown colour: nothing sent */
    CHECK(start_calls == 0);
}

static void test_clear(void)
{
    reset_strip();
    LedStripSetLed(0, 50, 60, 70);
    LedStripClear();
    CHECK(LedStripSendColor());
    int all_off = 1;
    for (uint8_t i = 0; i < LED_MAX; i++)
    {
        all_off &= (sent_grb(i) == 0);
    }
    CHECK(all_off);
}

static void test_timeout_and_other_timers(void)
{
    /* A different timer finishing must not end the transfer */
    reset_strip();
    finish_with = &htim2;
    CHECK(!LedStripSendColor());
    CHECK(stop_calls == 1); /* the driver stops its own DMA on timeout */

    /* DMA never finishes */
    reset_strip();
    finish_with = NULL;
    CHECK(!LedStripSendColor());

    /* Recovers normally afterwards */
    reset_strip();
    CHECK(LedStripSendColor());
}

int main(void)
{
    struct
    {
        const char *name;
        void (*fn)(void);
    } tests[] = {
        {"Bit timing meets the WS2812B datasheet", test_bit_timing_meets_datasheet},
        {"Frame layout and reset period", test_frame_layout},
        {"Colour order is GRB, MSB first", test_colour_order_is_grb_msb_first},
        {"LedStripSetLed works on its own", test_set_led_works_without_brightness_call},
        {"Brightness levels and clamping", test_brightness},
        {"Preset colours", test_presets},
        {"Out-of-range inputs are rejected", test_out_of_range_inputs},
        {"Clear turns every LED off", test_clear},
        {"Timeout and other timers' callbacks", test_timeout_and_other_timers},
    };

    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; i++)
    {
        int before = failures;
        tests[i].fn();
        printf("%s  %s\n", failures == before ? "PASS" : "FAIL", tests[i].name);
    }

    printf("\n%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
