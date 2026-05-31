#include <string.h>

#include "UartDriver.h"

#include "crc16.h"
#include "usart.h"


static uint8_t *activeReceiveBuffer;
static uint8_t *sideReceiveBuffer;

static uint8_t receiveBuffer1[DRV_UART_RECEIVE_BUFFER_SIZE];
static uint8_t receiveBuffer2[DRV_UART_RECEIVE_BUFFER_SIZE];
static uint8_t transmitBuffer[DRV_UART_TRANSMIT_BUFFER_SIZE];

static void (*on_rx_cplt)(const uint8_t *buffer);

static void (*on_tx_cplt)(void);

void RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size);

void TxCpltCallback(UART_HandleTypeDef *huart);

bool UartDriver_start(void) {
    activeReceiveBuffer = receiveBuffer1;
    sideReceiveBuffer = receiveBuffer2;

    HAL_UART_RegisterRxEventCallback(&huart3, RxEventCallback);
    HAL_UART_RegisterCallback(&huart3, HAL_UART_TX_COMPLETE_CB_ID, TxCpltCallback);

    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, activeReceiveBuffer, DRV_UART_RECEIVE_BUFFER_SIZE);

    return true;
}

bool UartDriver_set_rx_complete_callback(void (*f)(const uint8_t *buffer)) {
    on_rx_cplt = f;

    return true;
}

bool UartDriver_set_tx_complete_callback(void (*f)(void)) {
    on_tx_cplt = f;

    return true;
}

bool UartDriver_send(const uint8_t *const buf) {
    memcpy(transmitBuffer, buf, buf[0]);
    transmitBuffer[0] += 2; // add size of CRC16

    const uint16_t crc = crc16(transmitBuffer, buf[0]);

    transmitBuffer[buf[0]] = (uint8_t) crc;
    transmitBuffer[buf[0] + 1] = (uint8_t) (crc >> 8);

    HAL_UART_Transmit_DMA(&huart3, transmitBuffer, buf[0] + 2);

    return true;
}

void UartDriver_restart_receiver(void) {
    if (huart3.RxState != HAL_UART_STATE_BUSY_RX) {
        // at this point callback has swapped the buffer pointers
        (void) HAL_UARTEx_ReceiveToIdle_DMA(&huart3, activeReceiveBuffer, DRV_UART_RECEIVE_BUFFER_SIZE);
    }
}

void RxEventCallback(UART_HandleTypeDef *huart, const uint16_t Size) {
    // first, relaunch hardware DMA reception on the other buffer
    (void) HAL_UARTEx_ReceiveToIdle_DMA(&huart3, sideReceiveBuffer, DRV_UART_RECEIVE_BUFFER_SIZE);

    // then update local references
    {
        // restrict symbol visibility, but use static allocation for performance
        static uint8_t *tmp;

        tmp = sideReceiveBuffer;
        sideReceiveBuffer = activeReceiveBuffer;
        activeReceiveBuffer = tmp;
    }

    if (on_rx_cplt == NULL) {
        return;
    }

    // then process every received packet
    {
        static uint16_t offset;

        for (offset = 0; offset < Size; offset += sideReceiveBuffer[offset]) {
            // verify packet is not too short (1 byte for size, 1 byte for command and 2 bytes for CRC16)

            if (sideReceiveBuffer[offset] < 4) {
                // drop ALL remaining packets on failure
                return;
            }

            // verify packet length does not overflow received frame size
            if (offset + sideReceiveBuffer[offset] > Size) {
                return;
            }

            // verify packet is not corrupted
            if (crc16(sideReceiveBuffer + offset, sideReceiveBuffer[offset])) {
                return;
            }

            // exclude size of CRC16
            sideReceiveBuffer[offset] -= 2;

            // then call the callback
            on_rx_cplt(sideReceiveBuffer + offset);
        }
    }
}

void TxCpltCallback(UART_HandleTypeDef *huart) {
    if (on_tx_cplt == NULL) {
        return;
    }

    on_tx_cplt();
}
