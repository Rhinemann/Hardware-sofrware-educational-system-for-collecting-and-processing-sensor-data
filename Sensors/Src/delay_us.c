#include "delay_us.h"
#include "main.h"
#include "tim.h"

void delay_us(const uint16_t time) {
    __HAL_TIM_SET_COUNTER(&htim1, 0);
    while (__HAL_TIM_GET_COUNTER(&htim1) < time) {
    }
}
