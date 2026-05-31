#include "sr04.h"

#include "delay_us.h"

uint32_t captured_values[2] = {0};
uint32_t value_difference = 0;
bool first_is_captured = false; // is the first value captured ?
int icFlag = 0;

TIM_HandleTypeDef *sr_htim;

double SR04_distance = 0;

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) // if the interrupt source is channel1
    {
        if (first_is_captured) {
            captured_values[1] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1); // read second value
            __HAL_TIM_SET_COUNTER(htim, 0); // reset the counter

            if (captured_values[1] > captured_values[0]) {
                value_difference = captured_values[1] - captured_values[0];
            } else if (captured_values[0] > captured_values[1]) {
                value_difference = 0xffff - captured_values[0] + captured_values[1];
            }

            SR04_distance = value_difference * (0.034 / 2);
            first_is_captured = false;

            // set polarity to rising edge
            __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
            __HAL_TIM_DISABLE_IT(htim, TIM_IT_CC1);
        } else {
            captured_values[0] = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1); // read the first value
            first_is_captured = 1; // set the first captured as true

            // Now change the polarity to falling edge
            __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_FALLING);
        }
    }
}

void SR04_init(TIM_HandleTypeDef *htim) {
    sr_htim = htim;
    // HAL_TIM_RegisterCallback(htim, HAL_TIM_IC_CAPTURE_CB_ID, IcCaptureCallback);
}

void SR04_read(void) {
    HAL_GPIO_WritePin(SR06_TRIG_PORT, SR06_TRIG_PIN, GPIO_PIN_SET); // pull the TRIG pin HIGH
    delay_us(10); // wait for 10 us
    HAL_GPIO_WritePin(SR06_TRIG_PORT, SR06_TRIG_PIN, GPIO_PIN_RESET); // pull the TRIG pin low

    __HAL_TIM_ENABLE_IT(sr_htim, TIM_IT_CC1);
}
