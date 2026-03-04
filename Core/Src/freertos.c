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
#include <string.h>
#include <stdio.h>
#include "gpio.h"
#include "SensorData.h"
#include "ESP8266.h"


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
osThreadId defaultTaskHandle;
osThreadId SensorDataHandle;
osThreadId DataSendHandle;
osMessageQId SensorQueueHandle;
osMutexId SensorMutexHandle;

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void const * argument);
void SensorData_task(void const * argument);
void DataSend_Task(void const * argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* GetIdleTaskMemory prototype (linked to static allocation support) */
void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* USER CODE BEGIN GET_IDLE_TASK_MEMORY */
static StaticTask_t xIdleTaskTCBBuffer;
static StackType_t xIdleStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{
  *ppxIdleTaskTCBBuffer = &xIdleTaskTCBBuffer;
  *ppxIdleTaskStackBuffer = &xIdleStack[0];
  *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
  /* place for user code */
}
/* USER CODE END GET_IDLE_TASK_MEMORY */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */
  /* Create the mutex(es) */
  /* definition and creation of SensorMutex */
  osMutexDef(SensorMutex);
  SensorMutexHandle = osMutexCreate(osMutex(SensorMutex));

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* definition and creation of SensorQueue */
  osMessageQDef(SensorQueue, 5, uint16_t);
  SensorQueueHandle = osMessageCreate(osMessageQ(SensorQueue), NULL);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, StartDefaultTask, osPriorityNormal, 0, 128);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* definition and creation of SensorData */
  osThreadDef(SensorData, SensorData_task, osPriorityNormal, 0, 256);
  SensorDataHandle = osThreadCreate(osThread(SensorData), NULL);

  /* definition and creation of DataSend */
  osThreadDef(DataSend, DataSend_Task, osPriorityNormal, 0, 128);
  DataSendHandle = osThreadCreate(osThread(DataSend), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_SensorData_task */
/**
* @brief Function implementing the SensorData thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_SensorData_task */
void SensorData_task(void const * argument)
{
  /* USER CODE BEGIN SensorData_task */
	printf("[SensorTask] Task started, arg=%p\r\n", argument);
	SensorData_t data;
	TickType_t lastWakeTime = xTaskGetTickCount();
	
  /* Infinite loop */
  for(;;)
  {
		printf("[SensorTask] Loop start, tick=%lu\r\n", HAL_GetTick());
		if(xSemaphoreTake(SensorMutexHandle,portMAX_DELAY) == pdTRUE)
		{
						printf("[SensorTask] Mutex taken, reading sensors...\r\n");
            Sensors_read_all(&data);   // 注意你这次定义的是小写
            printf("[SensorTask] Read done: temp=%.1f humi=%.1f smoke=%.1f valid=%d\r\n",
                   data.temp, data.humi, data.smoke, data.is_valid);
            xSemaphoreGive(SensorMutexHandle);
		}
			xQueueSend(SensorQueueHandle,&data,pdMS_TO_TICKS(10));
		
			vTaskDelayUntil(&lastWakeTime,pdMS_TO_TICKS(5000));
		taskYIELD();
    
  }

	
  /* USER CODE END SensorData_task */
}

/* USER CODE BEGIN Header_DataSend_Task */
/**
* @brief Function implementing the DataSend thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_DataSend_Task */
void DataSend_Task(void const * argument)
{
  /* USER CODE BEGIN DataSend_Task */
	printf("[SendTask] Task started\r\n");
    SensorData_t data;
		ESP8266_Init();
    printf("[SendTask] Calling ESP8266_Init...\r\n");
    
    printf("[SendTask] ESP8266_Init finished\r\n");
	
  for(;;)
  {
		printf("[SendTask] Waiting for queue...\r\n");
        if (xQueueReceive(SensorQueueHandle, &data, portMAX_DELAY) == pdPASS)
        {
            printf("[SendTask] Received data: valid=%d\r\n", data.is_valid);
            if (data.is_valid)
            {
                printf("[SendTask] Publishing temp=%.1f humi=%.1f\r\n", data.temp, data.humi);
                SendData(data.temp, data.humi);
            }
        }

        osDelay(1);  // 可保留或删除
  }
  /* USER CODE END DataSend_Task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

