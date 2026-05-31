#ifndef __DRV_UART_H
#define __DRV_UART_H

#include "main.h"

#define DRV_UART_RECEIVE_BUFFER_SIZE 256
#define DRV_UART_TRANSMIT_BUFFER_SIZE 256

bool UartDriver_start(void);
bool UartDriver_set_rx_complete_callback(void (*f)(const uint8_t * buffer));
bool UartDriver_set_tx_complete_callback(void (*f)(void));
bool UartDriver_send(const uint8_t *buf);
void UartDriver_restart_receiver(void);


#endif /* __DRV_UART_H */
