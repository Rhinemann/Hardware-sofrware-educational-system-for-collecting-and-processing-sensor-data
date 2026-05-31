#include "dht11.h"
#include "delay_us.h"
#include "cmsis_os2.h"

Struct_DHT11 DHT11_reading = {0};

static constexpr uint16_t DHT_TIMEOUT = 1000;

void DHT11_init(void) {
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
    HAL_Delay(100);
}

DHT11_StatusTypeDef DHT11_read(Struct_DHT11 *dht11) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    uint8_t data_bits[5] = {0};

    // Check if the scheduler is running
    const osKernelState_t schedulerState = osKernelGetState();

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);

    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);
    // delay_us(20000);
    HAL_Delay(20);
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);

    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);

    // --- Enter Critical Section ONLY if scheduler is running ---
    if (schedulerState != osKernelInactive) {
        osKernelLock();
    }

    uint16_t loop_counter = DHT_TIMEOUT;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
        if (--loop_counter == 0) {
            if (schedulerState != osKernelInactive) osKernelUnlock();
            return DHT11_ERROR_TIMEOUT;
        }
    loop_counter = DHT_TIMEOUT;
    while (!HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
        if (--loop_counter == 0) {
            if (schedulerState != osKernelInactive) osKernelUnlock();
            return DHT11_ERROR_TIMEOUT;
        }
    loop_counter = DHT_TIMEOUT;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
        if (--loop_counter == 0) {
            if (schedulerState != osKernelInactive) osKernelUnlock();
            return DHT11_ERROR_TIMEOUT;
        }

    // --- Exit Critical Section ---
    if (schedulerState != osKernelInactive) {
        osKernelUnlock();
    }

    for (int i = 0; i < 40; i++) {
        loop_counter = DHT_TIMEOUT;
        while (!HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN)) if (--loop_counter == 0) return DHT11_ERROR_TIMEOUT;

        uint16_t high_pulse_time = 0;
        loop_counter = DHT_TIMEOUT;
        while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN)) {
            high_pulse_time++;
            delay_us(1);
            if (--loop_counter == 0) return DHT11_ERROR_TIMEOUT;
        }
        if (high_pulse_time > 40) data_bits[i / 8] |= 1 << (7 - i % 8);
    }

    const uint8_t sum = data_bits[0] + data_bits[1] + data_bits[2] + data_bits[3];
    if (sum == data_bits[4]) {
        dht11->humidity = data_bits[0];
        dht11->temperature = data_bits[2];
        return DHT11_OK;
    }
    return DHT11_ERROR_CHECKSUM;
}
