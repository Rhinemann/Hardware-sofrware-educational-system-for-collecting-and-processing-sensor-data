#include "main.h"

#include "../Inc/UartTransport.h"

#include <string.h>
#include <stdint.h>
#include "cmsis_os2.h"

#include "dht11.h"
#include "MPU6050.h"
#include "sr04.h"

#define SEND_BUFFER_SIZE 64
#define RECV_BUFFER_SIZE 32

#define LEN(x) ( sizeof(x) / sizeof((x)[0]) )

static uint8_t sendBuffer[SEND_BUFFER_SIZE];
static uint8_t recvBuffer[RECV_BUFFER_SIZE];
static uint8_t recvSize;

static osThreadAttr_t ta = {
    .stack_size = 64 * 4,
};

static void dispatch_not_a_command(void) {
}

static void dispatch_get_temperature(void) {
    sendBuffer[0] = 0x01;
    memcpy(sendBuffer + 1, &DHT11_reading.temperature, sizeof(DHT11_reading.temperature));
    UartTransport_send(sendBuffer, 1 + sizeof(DHT11_reading.temperature));
}

static void dispatch_get_humidity(void) {
    sendBuffer[0] = 0x02;
    memcpy(sendBuffer + 1, &DHT11_reading.humidity, sizeof(DHT11_reading.humidity));
    UartTransport_send(sendBuffer, 1 + sizeof(DHT11_reading.humidity));
}

static void dispatch_get_distance(void) {
    sendBuffer[0] = 0x03;
    memcpy(sendBuffer + 1, &SR04_distance, sizeof(SR04_distance));
    UartTransport_send(sendBuffer, 1 + sizeof(SR04_distance));
}

static void dispatch_get_accelerometer(void) {
    sendBuffer[0] = 0x04;
    memcpy(sendBuffer + 1, &MPU6050_reading.acc_x, sizeof(MPU6050_reading.acc_x));
    memcpy(sendBuffer + 5, &MPU6050_reading.acc_y, sizeof(MPU6050_reading.acc_y));
    memcpy(sendBuffer + 9, &MPU6050_reading.acc_z, sizeof(MPU6050_reading.acc_z));
    UartTransport_send(sendBuffer, 13);
}

static void dispatch_get_gyroscope(void) {
    sendBuffer[0] = 0x05;
    memcpy(sendBuffer + 1, &MPU6050_reading.gyro_x, sizeof(MPU6050_reading.gyro_x));
    memcpy(sendBuffer + 5, &MPU6050_reading.gyro_y, sizeof(MPU6050_reading.gyro_y));
    memcpy(sendBuffer + 9, &MPU6050_reading.gyro_z, sizeof(MPU6050_reading.gyro_z));
    UartTransport_send(sendBuffer, 13);
}

static void (*dispatch_table[])(void) = {
    dispatch_not_a_command,
    dispatch_get_temperature,
    dispatch_get_humidity,
    dispatch_get_distance,
    dispatch_get_accelerometer,
    dispatch_get_gyroscope,
};

void ProtocolHandler_processTask(void *d) {
    UNUSED(d);

    UartTransport_init();

    for (; ;) {
        UartTransport_receive(recvBuffer, &recvSize);

        if (recvBuffer[0] >= LEN(dispatch_table))
            continue;

        dispatch_table[recvBuffer[0]]();
    }
}

void ProtocolHandler_init(void) {
    (void) osThreadNew(ProtocolHandler_processTask, NULL, &ta);
}
