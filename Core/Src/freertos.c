/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "dht11.h"
#include "MPU6050.h"
#include "sr04.h"
#include <stdio.h>
#include <string.h>

#include "tim.h"
#include "../../Communication/Inc/ProtocolHandler.h"

#include "usart.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for distanceSensor */
osThreadId_t distanceSensorHandle;
const osThreadAttr_t distanceSensor_attributes = {
  .name = "distanceSensor",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for accelerometerTask */
osThreadId_t accelerometerTaskHandle;
const osThreadAttr_t accelerometerTask_attributes = {
  .name = "accelerometerTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for temperatureTask */
osThreadId_t temperatureTaskHandle;
const osThreadAttr_t temperatureTask_attributes = {
  .name = "temperatureTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for criticalSection */
osMutexId_t criticalSectionHandle;
const osMutexAttr_t criticalSection_attributes = {
  .name = "criticalSection"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void startDistanceSensorTask(void *argument);
void startAccelerometerTask(void *argument);
void startTemperatureTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* creation of criticalSection */
  criticalSectionHandle = osMutexNew(&criticalSection_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
    /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
    /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
    /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
    /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of distanceSensor */
  distanceSensorHandle = osThreadNew(startDistanceSensorTask, NULL, &distanceSensor_attributes);

  /* creation of accelerometerTask */
  accelerometerTaskHandle = osThreadNew(startAccelerometerTask, NULL, &accelerometerTask_attributes);

  /* creation of temperatureTask */
  temperatureTaskHandle = osThreadNew(startTemperatureTask, NULL, &temperatureTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
    /* add threads, ... */
    ProtocolHandler_init();
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
    /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_startDistanceSensorTask */
/**
* @brief Function implementing the distanceSensor thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_startDistanceSensorTask */
void startDistanceSensorTask(void *argument)
{
  /* USER CODE BEGIN startDistanceSensorTask */
  SR04_init(&htim1);
    /* Infinite loop */
    for (;;) {
        osMutexAcquire(criticalSectionHandle, osWaitForever);
        SR04_read();
        osMutexRelease(criticalSectionHandle);
        osDelay(1000);
    }
  /* USER CODE END startDistanceSensorTask */
}

/* USER CODE BEGIN Header_startAccelerometerTask */
/**
* @brief Function implementing the accelerometerTa thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_startAccelerometerTask */
void startAccelerometerTask(void *argument)
{
  /* USER CODE BEGIN startAccelerometerTask */
    MPU6050_Initialization();
    /* Infinite loop */
    for (;;) {
        osMutexAcquire(criticalSectionHandle, osWaitForever);
        if (MPU6050_DataReady() == 1) MPU6050_ProcessData(&MPU6050_reading);
        osMutexRelease(criticalSectionHandle);
        osDelay(1000);
    }
  /* USER CODE END startAccelerometerTask */
}

/* USER CODE BEGIN Header_startTemperatureTask */
/**
* @brief Function implementing the temperatureTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_startTemperatureTask */
void startTemperatureTask(void *argument)
{
  /* USER CODE BEGIN startTemperatureTask */
    DHT11_init();
    /* Infinite loop */
    for (;;) {
        // --- Read DHT11 ---
        osMutexAcquire(criticalSectionHandle, osWaitForever);
        DHT11_read(&DHT11_reading);
        osMutexRelease(criticalSectionHandle);
        osDelay(1000);
    }
  /* USER CODE END startTemperatureTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

