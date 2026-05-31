#include "MPU6050.h"

#include <stdio.h>

#include "main.h"
#include "i2c.h"

#define MPU6050_ADDR 0xD0

#define MPU6050_SMPRT_DIV 0X19
#define MPU6050_WHO_AM_I 0X75
#define MPU6050_CONFIG 0X1A
#define MPU6050_GYRO_CONFIG 0X1B
#define MPU6050_ACCEL_CONFIG 0X1C
#define MPU6050_INT_PIN_CFG 0X37
#define MPU6050_INT_ENABLE 0X38
#define MPU6050_INT_STATUS 0X3A
#define MPU6050_ACCEL_XOUT_H 0X3B
#define MPU6050_ACCEL_XOUT_L 0X3C
#define MPU6050_PWR_MGMT_1 0X6B //most important

//GYRO FULL SCALE setting
/*FS_SEL  Full Scale Range
  0    	+-250 degree/s
  1		+-500 degree/s
  2		+-1000 degree/s
  3		+-2000 degree/s	*/
constexpr uint8_t FS_SCALE_GYRO = 0x1;

//ACCEL FULL SCALE setting
/*FS_SEL  Full Scale Range
  0    	+-2g
  1		+-4g
  2		+-8g
  3		+-16g	*/
constexpr uint8_t FS_SCALE_ACC = 0x1;

Struct_MPU6050 MPU6050_reading = {0};

static float LSB_Sensitivity_ACC;
static float LSB_Sensitivity_GYRO;

void MPU6050_Writebyte(const uint8_t reg_addr, uint8_t val) {
    HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR, reg_addr, I2C_MEMADD_SIZE_8BIT, &val, 1, 1);
}

void MPU6050_Writebytes(const uint8_t reg_addr, const uint8_t len, uint8_t *data) {
    HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR, reg_addr, I2C_MEMADD_SIZE_8BIT, data, len, 1);
}

void MPU6050_Readbyte(const uint8_t reg_addr, uint8_t *data) {
    HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR, reg_addr, I2C_MEMADD_SIZE_8BIT, data, 1, 1);
}

void MPU6050_Readbytes(const uint8_t reg_addr, const uint8_t len, uint8_t *data) {
    HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR, reg_addr, I2C_MEMADD_SIZE_8BIT, data, len, 1);
}

void MPU6050_Initialization(void) {
    HAL_Delay(50);
    uint8_t who_am_i = 0;

    // do {
    //     MPU6050_Readbyte(MPU6050_WHO_AM_I, &who_am_i);
    //     if (who_am_i == 0x72) {
    //         // printf("MPU6050 who_am_i = 0x%02x...OK\n", who_am_i);
    //         break;
    //     }
    //     HAL_Delay(100);
    // } while (true);

    //Reset the whole module before initialization
    MPU6050_Writebyte(MPU6050_PWR_MGMT_1, 0x1 << 7);
    HAL_Delay(100);

    //Power Management setting
    /* Default is sleep mode
     * necessary to wake up MPU6050*/
    MPU6050_Writebyte(MPU6050_PWR_MGMT_1, 0x00);
    HAL_Delay(50);

    //Sample rate divider
    /*Sample Rate = Gyroscope Output Rate / (1 + SMPRT_DIV) */
    MPU6050_Writebyte(MPU6050_SMPRT_DIV, 39); // Sample Rate = 200Hz
    HAL_Delay(50);

    //FSYNC and DLPF setting
    /*DLPF is set to 0*/
    MPU6050_Writebyte(MPU6050_CONFIG, 0x00);
    HAL_Delay(50);

    MPU6050_Writebyte(MPU6050_GYRO_CONFIG, FS_SCALE_GYRO << 3);
    HAL_Delay(50);

    MPU6050_Writebyte(MPU6050_ACCEL_CONFIG, FS_SCALE_ACC << 3);
    HAL_Delay(50);

    MPU6050_Get_LSB_Sensitivity();

    //Interrupt PIN setting
    constexpr uint8_t INT_LEVEL = 0x0; //0 - active high, 1 - active low
    constexpr uint8_t LATCH_INT_EN = 0x0; //0 - INT 50us pulse, 1 - interrupt clear required
    constexpr uint8_t INT_RD_CLEAR = 0x1;
    //0 - INT flag cleared by reading INT_STATUS, 1 - INT flag cleared by any read operation
    MPU6050_Writebyte(MPU6050_INT_PIN_CFG, INT_LEVEL << 7 | LATCH_INT_EN << 5 | INT_RD_CLEAR << 4); //
    HAL_Delay(50);

    //Interrupt enable setting
    constexpr uint8_t DATA_RDY_EN = 0x1; // 1 - enable, 0 - disable
    MPU6050_Writebyte(MPU6050_INT_ENABLE, DATA_RDY_EN);
    HAL_Delay(50);
}

/*Get Raw Data from sensor*/
void MPU6050_Get6AxisRawData(Struct_MPU6050 *mpu6050) {
    uint8_t data[14];
    MPU6050_Readbytes(MPU6050_ACCEL_XOUT_H, 14, data);

    mpu6050->acc_x_raw = data[0] << 8 | data[1];
    mpu6050->acc_y_raw = data[2] << 8 | data[3];
    mpu6050->acc_z_raw = data[4] << 8 | data[5];

    mpu6050->temperature_raw = data[6] << 8 | data[7];

    mpu6050->gyro_x_raw = data[8] << 8 | data[9];
    mpu6050->gyro_y_raw = data[10] << 8 | data[11];
    mpu6050->gyro_z_raw = data[12] << 8 | data[13];
}

void MPU6050_Get_LSB_Sensitivity() {
    switch (FS_SCALE_GYRO) {
        case 0:
            LSB_Sensitivity_GYRO = 131.f;
            break;
        case 1:
            LSB_Sensitivity_GYRO = 65.5f;
            break;
        case 2:
            LSB_Sensitivity_GYRO = 32.8f;
            break;
        case 3:
            LSB_Sensitivity_GYRO = 16.4f;
            break;
        default: break;
    }
    switch (FS_SCALE_ACC) {
        case 0:
            LSB_Sensitivity_ACC = 16384.f;
            break;
        case 1:
            LSB_Sensitivity_ACC = 8192.f;
            break;
        case 2:
            LSB_Sensitivity_ACC = 4096.f;
            break;
        case 3:
            LSB_Sensitivity_ACC = 2048.f;
            break;
        default: break;
    }
}

/*Convert Unit. acc_raw -> g, gyro_raw -> degree per second*/
void MPU6050_DataConvert(Struct_MPU6050 *mpu6050) {
    mpu6050->acc_x = mpu6050->acc_x_raw / LSB_Sensitivity_ACC;
    mpu6050->acc_y = mpu6050->acc_y_raw / LSB_Sensitivity_ACC;
    mpu6050->acc_z = mpu6050->acc_z_raw / LSB_Sensitivity_ACC;

    mpu6050->temperature = (float) mpu6050->temperature_raw / 340 + 36.53f;

    mpu6050->gyro_x = mpu6050->gyro_x_raw / LSB_Sensitivity_GYRO;
    mpu6050->gyro_y = mpu6050->gyro_y_raw / LSB_Sensitivity_GYRO;
    mpu6050->gyro_z = mpu6050->gyro_z_raw / LSB_Sensitivity_GYRO;
}


GPIO_PinState MPU6050_DataReady(void) {
    return HAL_GPIO_ReadPin(MPU6050_INT_PORT, MPU6050_INT_PIN);
}

void MPU6050_ProcessData(Struct_MPU6050 *mpu6050) {
    MPU6050_Get6AxisRawData(mpu6050);
    MPU6050_DataConvert(mpu6050);
}
