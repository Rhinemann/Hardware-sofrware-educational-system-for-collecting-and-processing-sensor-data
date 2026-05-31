#pragma once

#include "main.h"

typedef struct {
    float acc_x;
    float acc_y;
    float acc_z;
    float temperature;
    float gyro_x;
    float gyro_y;
    float gyro_z;

    int16_t acc_x_raw;
    int16_t acc_y_raw;
    int16_t acc_z_raw;
    int16_t temperature_raw;
    int16_t gyro_x_raw;
    int16_t gyro_y_raw;
    int16_t gyro_z_raw;
} Struct_MPU6050;

extern Struct_MPU6050 MPU6050_reading;

void MPU6050_Writebyte(uint8_t reg_addr, uint8_t val);

void MPU6050_Writebytes(uint8_t reg_addr, uint8_t len, uint8_t *data);

void MPU6050_Readbyte(uint8_t reg_addr, uint8_t *data);

void MPU6050_Readbytes(uint8_t reg_addr, uint8_t len, uint8_t *data);

void MPU6050_Initialization(void);

void MPU6050_Get6AxisRawData(Struct_MPU6050 *mpu6050);

GPIO_PinState MPU6050_DataReady(void);

void MPU6050_Get_LSB_Sensitivity();

void MPU6050_DataConvert(Struct_MPU6050 *mpu6050);

void MPU6050_ProcessData(Struct_MPU6050 *mpu6050);
