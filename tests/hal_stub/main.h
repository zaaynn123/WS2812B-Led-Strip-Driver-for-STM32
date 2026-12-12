/* Minimal stand-in for the STM32 HAL, used only by the host tests. */
#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>

typedef struct
{
    void *Instance;
} TIM_HandleTypeDef;

typedef enum
{
    HAL_OK    = 0,
    HAL_ERROR = 1
} HAL_StatusTypeDef;

#define TIM_CHANNEL_1 0x00000000U

HAL_StatusTypeDef HAL_TIM_PWM_Start_DMA(TIM_HandleTypeDef *htim, uint32_t Channel, const uint32_t *pData,
                                        uint16_t Length);
HAL_StatusTypeDef HAL_TIM_PWM_Stop_DMA(TIM_HandleTypeDef *htim, uint32_t Channel);
void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim);
uint32_t HAL_GetTick(void);

#endif /* MAIN_H */
