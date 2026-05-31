#include <string.h>

#include "../Inc/UartTransport.h"
#include "cmsis_os2.h"

#include "../Inc/UartDriver.h"

#define FLAG_TRANSMIT_FINISH 0x1

static osMessageQueueId_t sendQ;
static osMessageQueueId_t recvQ;

static osEventFlagsId_t ef;

static osThreadAttr_t ta = {
    .stack_size = 64 * 4
};

void UARTTransport_sendTask(void *argument) {
    static uint8_t sendMessageBuffer[UART_TRANSPORT_SEND_BUFFER_SIZE];

    while (true) {
        if (osMessageQueueGet(sendQ, sendMessageBuffer, nullptr, osWaitForever))
            continue;

        UartDriver_send(sendMessageBuffer);

        osEventFlagsWait(ef, FLAG_TRANSMIT_FINISH, 0, osWaitForever);
    }
}

void UartTransport_onRxComplete(const uint8_t *const buffer) {
    (void) osMessageQueuePut(recvQ, buffer, 0, 0);
}

void UartTransport_onTxComplete(void) {
    (void) osEventFlagsSet(ef, FLAG_TRANSMIT_FINISH);
}

void UartTransport_init(void) {
    (void) UartDriver_set_rx_complete_callback(UartTransport_onRxComplete);
    (void) UartDriver_set_tx_complete_callback(UartTransport_onTxComplete);

    (void) UartDriver_start();

    ef = osEventFlagsNew(nullptr);

    sendQ = osMessageQueueNew(16, UART_TRANSPORT_SEND_BUFFER_SIZE, NULL);
    recvQ = osMessageQueueNew(16, UART_TRANSPORT_RECV_BUFFER_SIZE, NULL);

    (void) osThreadNew(UARTTransport_sendTask, NULL, &ta);
}

void UartTransport_receive(uint8_t *const buf, uint8_t *const size) {
    static uint8_t recvBuffer[UART_TRANSPORT_RECV_BUFFER_SIZE];

    while (osMessageQueueGet(recvQ, recvBuffer, nullptr, 50) != osOK) {
        UartDriver_restart_receiver();
    }

    *size = recvBuffer[0] - 1;
    memcpy(buf, recvBuffer + 1, *size);
}

void UartTransport_send(const uint8_t *const buf, const uint8_t size) {
    static uint8_t sendEncodingBuffer[UART_TRANSPORT_SEND_BUFFER_SIZE];

    sendEncodingBuffer[0] = size + 1;
    memcpy(sendEncodingBuffer + 1, buf, size);

    (void) osMessageQueuePut(sendQ, sendEncodingBuffer, 0, osWaitForever);
}
