/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2024 STMicroelectronics.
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

#include "main.h"
#include "cmsis_os.h"
#include <queue>
#include <cstring>
#include <cstdio>
#include <array>
#include <cstdint>
#include <messenger.hpp>
#include <messanger_bno.hpp>
#include "main.h"
#include "string.h"
#include "FreeRTOS.h"
#include "semphr.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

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
CAN_HandleTypeDef hcan1;
CAN_HandleTypeDef hcan2;

UART_HandleTypeDef huart2;
CAN_RxHeaderTypeDef RxHeader;
uint32_t message = 0;
uint32_t click = 0;
osThreadId can1_transmitHandle;
osThreadId can2_transmitHandle;
osThreadId bno1_generatorHandle;
osThreadId bno2_generatorHandle;
osThreadId can_receive1Handle;
osThreadId can_receive2Handle;
osThreadId uart_transmitHandle;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
//Inits
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_CAN1_Init(void);
void MX_CAN1_NormalMode_Init(void);
static void MX_CAN2_Init(void);
void MX_CAN2_NormalMode_Init(void);
static void CAN1_Filter_Config(void);
static void CAN2_Filter_Config(void);
//Tasks
void can1_tx_task(void const *argument);
void can2_tx_task(void const *argument);
void bno1_generator_task(void const *argument);
void bno2_generator_task(void const *argument);
void can_rx_task1(void const *argument);
void can_rx_task2(void const *argument);
void uart_transmit_task(void const *argument);

//Log
void print2uart(char *message);
//#define print2uart(buffer) HAL_UART_Transmit(&huart2,(uint8_t*)buffer,strlen(buffer),HAL_MAX_DELAY);

std::queue<uint8_t> uart_tx_queue;
std::queue<Msg_bno> tx_main_queue;
std::queue<uint64_pack> task1_rx_queue;
std::queue<uint64_pack> task2_rx_queue;

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {
	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_USART2_UART_Init();

	//  MX_CAN1_Init(); //loop-back mode
	MX_CAN1_NormalMode_Init();
	//MX_CAN2_Init(); //loop-back mode
	MX_CAN2_NormalMode_Init();
	CAN1_Filter_Config();
	CAN2_Filter_Config();
	//CAN1 Cllback
	if (HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING)
			!= HAL_OK) {
		Error_Handler();
	}
	HAL_CAN_Start(&hcan1);

	//CAN2 Callback
	if (HAL_CAN_ActivateNotification(&hcan2, CAN_IT_RX_FIFO0_MSG_PENDING)
			!= HAL_OK) {
		Error_Handler();
	}
	HAL_CAN_Start(&hcan2);

	char msg[100];
	sprintf(msg, "Start CAN1/2 testing:\r\n");
	HAL_UART_Transmit(&huart2, (uint8_t*) msg, strlen(msg), HAL_MAX_DELAY);

	/* USER CODE BEGIN 2 */

	/* USER CODE END 2 */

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
	/* definition and creation of CAN1_transmit */
	//	bno1_generator_taskHandle = osThreadNew(bno1_generator_task_Handle, NULL, &bno1_generator_task_attributes);
	osThreadDef(can1_transmit, can1_tx_task, osPriorityNormal, 0, 512);
	can1_transmitHandle = osThreadCreate(osThread(can1_transmit), NULL);

	/* definition and creation of CAN2_transmit */
	osThreadDef(can2_transmit, can2_tx_task, osPriorityNormal, 0, 512);
	can2_transmitHandle = osThreadCreate(osThread(can2_transmit), NULL);

	/* definition and creation of CAN1_transmit */
	osThreadDef(bno1_generator, bno1_generator_task, osPriorityNormal, 0, 256);
	bno1_generatorHandle = osThreadCreate(osThread(bno1_generator), NULL);

	/* definition and creation of CAN1_transmit */
	osThreadDef(bno2_generator, bno2_generator_task, osPriorityHigh, 0, 256);
	bno2_generatorHandle = osThreadCreate(osThread(bno2_generator), NULL);

	osThreadDef(can_receive1, can_rx_task1, osPriorityNormal, 0, 256);
	can_receive1Handle = osThreadCreate(osThread(can_receive1), NULL);

	osThreadDef(can_receive2, can_rx_task2, osPriorityNormal, 0, 256);
	can_receive1Handle = osThreadCreate(osThread(can_receive2), NULL);

	osThreadDef(uart_transmit, uart_transmit_task, osPriorityNormal, 0, 256);
	uart_transmitHandle = osThreadCreate(osThread(uart_transmit), NULL);

	/* USER CODE BEGIN RTOS_THREADS */
	/* add threads, ... */
	/* USER CODE END RTOS_THREADS */

	/* Start scheduler */
	osKernelStart();

	/* We should never get here as control is now taken by the scheduler */
	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1) {
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */
	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };
	HAL_StatusTypeDef ret = HAL_OK;

	/** Configure the main internal regulator output voltage
	 */
	__HAL_RCC_PWR_CLK_ENABLE();
	__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
	RCC_OscInitStruct.HSEState = RCC_HSE_ON;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
	RCC_OscInitStruct.PLL.PLLM = 8;
	RCC_OscInitStruct.PLL.PLLN = 360;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = 2;
	RCC_OscInitStruct.PLL.PLLR = 2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	/** Activate the Over-Drive mode
	 */
	if (HAL_PWREx_EnableOverDrive() != HAL_OK) {
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
		Error_Handler();
	}
}

/**
 * @brief CAN1 Initialization Function
 * @param None
 * @retval None
 */
void MX_CAN1_NormalMode_Init(void) {
	hcan1.Instance = CAN1;
	hcan1.Init.Mode = CAN_MODE_NORMAL;

	hcan1.Init.Prescaler = 5;
	hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
	hcan1.Init.TimeSeg1 = CAN_BS1_6TQ;
	hcan1.Init.TimeSeg2 = CAN_BS2_2TQ;

	hcan1.Init.TimeTriggeredMode = DISABLE;
	hcan1.Init.AutoBusOff = DISABLE;
	hcan1.Init.AutoWakeUp = DISABLE;
	hcan1.Init.AutoRetransmission = DISABLE;
	hcan1.Init.ReceiveFifoLocked = DISABLE;
	hcan1.Init.TransmitFifoPriority = DISABLE;
	if (HAL_CAN_Init(&hcan1) != HAL_OK) {
		Error_Handler();
	}
}

static void MX_CAN1_Init(void) {
	hcan1.Instance = CAN1;
	hcan1.Init.Mode = CAN_MODE_LOOPBACK;

	hcan1.Init.Prescaler = 5;
	hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
	hcan1.Init.TimeSeg1 = CAN_BS1_6TQ;
	hcan1.Init.TimeSeg2 = CAN_BS2_2TQ;

	hcan1.Init.TimeTriggeredMode = DISABLE;
	hcan1.Init.AutoBusOff = DISABLE;
	hcan1.Init.AutoWakeUp = DISABLE;
	hcan1.Init.AutoRetransmission = ENABLE;
	hcan1.Init.ReceiveFifoLocked = DISABLE;
	hcan1.Init.TransmitFifoPriority = DISABLE;
	if (HAL_CAN_Init(&hcan1) != HAL_OK) {
		Error_Handler();
	}
}

/**
 * @brief CAN1 Initialization Function
 * @param None
 * @retval None
 */
void MX_CAN2_NormalMode_Init(void) {
	hcan2.Instance = CAN2;
	hcan2.Init.Mode = CAN_MODE_NORMAL;

	hcan2.Init.Prescaler = 5;
	hcan2.Init.SyncJumpWidth = CAN_SJW_1TQ;
	hcan2.Init.TimeSeg1 = CAN_BS1_6TQ;
	hcan2.Init.TimeSeg2 = CAN_BS2_2TQ;

	hcan2.Init.TimeTriggeredMode = DISABLE;
	hcan2.Init.AutoBusOff = DISABLE;
	hcan2.Init.AutoWakeUp = DISABLE;
	hcan2.Init.AutoRetransmission = DISABLE;
	hcan2.Init.ReceiveFifoLocked = DISABLE;
	hcan2.Init.TransmitFifoPriority = DISABLE;
	if (HAL_CAN_Init(&hcan2) != HAL_OK) {
		Error_Handler();
	}
}

static void MX_CAN2_Init(void) {
	hcan2.Instance = CAN2;
	hcan2.Init.Mode = CAN_MODE_LOOPBACK;

	hcan2.Init.Prescaler = 5;
	hcan2.Init.SyncJumpWidth = CAN_SJW_1TQ;
	hcan2.Init.TimeSeg1 = CAN_BS1_6TQ;
	hcan2.Init.TimeSeg2 = CAN_BS2_2TQ;

	hcan2.Init.TimeTriggeredMode = DISABLE;
	hcan2.Init.AutoBusOff = DISABLE;
	hcan2.Init.AutoWakeUp = DISABLE;
	hcan2.Init.AutoRetransmission = ENABLE;
	hcan2.Init.ReceiveFifoLocked = DISABLE;
	hcan2.Init.TransmitFifoPriority = DISABLE;
	if (HAL_CAN_Init(&hcan2) != HAL_OK) {
		Error_Handler();
	}
}

/**
 * @brief USART2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART2_UART_Init(void) {

	/* USER CODE BEGIN USART2_Init 0 */

	/* USER CODE END USART2_Init 0 */

	/* USER CODE BEGIN USART2_Init 1 */

	/* USER CODE END USART2_Init 1 */
	huart2.Instance = USART2;
	huart2.Init.BaudRate = 115200;
	huart2.Init.WordLength = UART_WORDLENGTH_8B;
	huart2.Init.StopBits = UART_STOPBITS_1;
	huart2.Init.Parity = UART_PARITY_NONE;
	huart2.Init.Mode = UART_MODE_TX_RX;
	huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart2.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart2) != HAL_OK) {
		Error_Handler();
	}
	/* USER CODE BEGIN USART2_Init 2 */

	/* USER CODE END USART2_Init 2 */

}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
	GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	/* USER CODE BEGIN MX_GPIO_Init_1 */
	/* USER CODE END MX_GPIO_Init_1 */

	/* GPIO Ports Clock Enable */
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOH_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();

	/*Configure GPIO pin Output Level */
	HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

	/*Configure GPIO pin : B1_Pin */
	GPIO_InitStruct.Pin = B1_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

	/*Configure GPIO pin : LD2_Pin */
	GPIO_InitStruct.Pin = LD2_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

	/* USER CODE BEGIN MX_GPIO_Init_2 */
	/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_can1_tx_task */

/*
 * SEND DATA
 */

/* USER CODE BEGIN Header_bno1_task_Handle */
/**
 * @brief  Function implementing the bno_gen1_task thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_bno_gen1_task_Handle */
void bno1_generator_task(void const *argument) {
	bno055_vector_t vector = { 1.0, 2.0, 3.0, 4.0 }; // Sample vector data
	Msg_bno message1(1, 		// Task ID
			1, 		// Payload ID
			vector 	// Payload
			);
	char buffer[100];
	/* Infinite loop */
	for (;;) {
		osDelay(4000);
		snprintf(buffer, sizeof(buffer),
				"bno1_generator_task to tx_main_queue: TargetID=%d, DataID=%d\n\r",
				message1.packet[0].targetTaskId, message1.packet[0].payloadId);
		print2uart(buffer);
		// add message to the messenger queue
		tx_main_queue.push(message1);
	}
}

/* USER CODE BEGIN Header_bno2_task_Handle */
/**
 * @brief  Function implementing the bno_gen2_task thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_bno_gen1_task_Handle */
void bno2_generator_task(void const *argument) {
	bno055_vector_t vector = { 5.0, 6.0, 7.0, 8.0 }; // Sample vector data
	Msg_bno message2(2, 		// Task ID
			2, 		// Payload ID
			vector 	// Payload
			);
	char buffer[100];
	/* Infinite loop */
	for (;;) {
		osDelay(5000);
		snprintf(buffer, sizeof(buffer),
				"bno2_generator_task to tx_main_queue: TargetID=%d, DataID=%d\n\r",
				message2.packet[0].targetTaskId, message2.packet[0].payloadId);
		print2uart(buffer);
		// add message to the messenger queue
		tx_main_queue.push(message2);
	}
}

/**
 * @brief  Function implementing the CAN1_transmit thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_can1_tx_task */
void can1_tx_task(void const *argument) {
	CAN_TxHeaderTypeDef TxHeader;
	uint32_t TxMailBox;
	char buffer[100];

	/* Infinite loop */
	for (;;) {

		osDelay(1);

		//osStatus_t mutex_status = osMutexAcquire(tx_main_queue_mutex, osWaitForever);
		//if (mutex_status == osOK) {

		if (!tx_main_queue.empty()) {
			// Получаем первое сообщение из очереди
			Msg_bno msg = tx_main_queue.front();
			// Формируем массив байтов для передачи по CAN

			// Заполняем заголовок CAN-сообщения
			TxHeader.DLC = 8;
			TxHeader.StdId = 0x234;
			TxHeader.IDE = CAN_ID_STD;
			TxHeader.RTR = CAN_RTR_DATA; // Запрос данных
			TxHeader.TransmitGlobalTime = DISABLE;
			for (int i = 0; i < 8; i++) {
				// Ждем завершения передачи сообщения
				while (HAL_CAN_IsTxMessagePending(&hcan1, TxMailBox))
					;
				// Пытаемся добавить сообщение в очередь передачи CAN
				if (HAL_CAN_AddTxMessage(&hcan1, &TxHeader,
						msg.packet[i].bytearray, &TxMailBox) != HAL_OK) {
					Error_Handler();
				}

			}
			snprintf(buffer, sizeof(buffer),
					"can1_tx_task to can1: ID=%d, Data=%d\n\r",
					msg.packet[0].targetTaskId, msg.packet[0].payloadId);
			print2uart(buffer);
			// Добавляем сообщение в очередь обработки
			tx_main_queue.pop();
			// Удаляем переданное сообщение из очереди

			//osMutexRelease(tx_main_queue_mutex);
		}
	}
}

/* USER CODE BEGIN Header_can2_tx_task */
/**
 * @brief Function implementing the CAN2_transmit thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_can2_tx_task */
void can2_tx_task(void const *argument) {
	CAN_TxHeaderTypeDef TxHeader;
	uint32_t TxMailBox;
	char our_message[8];
	/* USER CODE BEGIN 5 */
	/* Infinite loop */
	for (;;) {
		osDelay(2000);

		//		sprintf(our_message,"%lx", ++message);
		//		TxHeader.DLC = 8;
		//		TxHeader.StdId = 0x123;
		//		TxHeader.IDE = CAN_ID_STD;
		//		TxHeader.RTR = 	CAN_RTR_DATA;  //request data
		//	    TxHeader.TransmitGlobalTime = DISABLE;
		//		if(HAL_CAN_AddTxMessage(&hcan2,&TxHeader,(uint8_t*)our_message,&TxMailBox) != HAL_OK)
		//		{
		//			Error_Handler();
		//		}
		//		while(HAL_CAN_IsTxMessagePending(&hcan2,TxMailBox));

	}
	/* USER CODE END 5 */
}

void can_rx_task1(void const *argument) {
	Msg_bno bno_message_pack;
	uint8_t packet_number = 0;
	char buffer[100];
	for (;;) {
		// Check if there are messages in the rx_main_queue
		if (!task1_rx_queue.empty()) {
			bno_message_pack.packet[packet_number++] = task1_rx_queue.front();
			if (packet_number == BNO_PACK_LENGTH) {
				packet_number = 0;
				bno055_vector_t bno_message = bno_message_pack.get_payload();
				snprintf(buffer, sizeof(buffer),
						"can_rx_task1: received w=%lf x=%lf y=%lf z=%lf \n\r",
						bno_message.w, bno_message.x, bno_message.y,
						bno_message.z);
				print2uart(buffer);
			}
			task1_rx_queue.pop();
		}
		osDelay(100);
	}
}

void can_rx_task2(void const *argument) {
	Msg_bno bno_message_pack;
	uint8_t packet_number = 0;
	char buffer[100];
	for (;;) {
		// Check if there are messages in the rx_main_queue
		if (!task2_rx_queue.empty()) {
			bno_message_pack.packet[packet_number++] = task2_rx_queue.front();
			if (packet_number == BNO_PACK_LENGTH) {
				packet_number = 0;
				bno055_vector_t bno_message = bno_message_pack.get_payload();
				snprintf(buffer, sizeof(buffer),
						"can_rx_task2: received w=%lf x=%lf y=%lf z=%lf \n\r",
						bno_message.w, bno_message.x, bno_message.y,
						bno_message.z);
				print2uart(buffer);
			}
			task2_rx_queue.pop();
		}
		osDelay(100);
	}
}

/* USER CODE BEGIN Header_can1_transmit_Handle */
/**
 * @brief Function implementing the can1_transmit thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_can1_transmit_Handle */
void uart_transmit_task(void const *argument) {
	uint8_t uart_pack[UART_PACK_LENGTH + 1];
	/* Infinite loop */
	for (;;) {
		if (!uart_tx_queue.empty()) {
			uint8_t index = 0;
			while (!uart_tx_queue.empty() && index < UART_PACK_LENGTH) {
				uart_pack[index++] = uart_tx_queue.front();
				uart_tx_queue.pop();
			}
			uart_pack[index] = '\0';
			HAL_UART_Transmit(&huart2, (uint8_t*) uart_pack, index, 100);
		}
		osDelay(10);
	}
}

/**
 * @brief  Period elapsed callback in non blocking mode
 * @note   This function is called  when TIM1 interrupt took place, inside
 * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
 * a global variable "uwTick" used as application time base.
 * @param  htim : TIM handle
 * @retval None
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	/* USER CODE BEGIN Callback 0 */

	/* USER CODE END Callback 0 */
	if (htim->Instance == TIM1) {
		HAL_IncTick();
	}
	/* USER CODE BEGIN Callback 1 */

	/* USER CODE END Callback 1 */
}

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
	/* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line)
{
	/* USER CODE BEGIN 6 */
	/* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
	/* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

void CAN1_Filter_Config(void) {
	CAN_FilterTypeDef can1_filter_init;

	can1_filter_init.SlaveStartFilterBank = 14;
	can1_filter_init.FilterActivation = ENABLE;
	can1_filter_init.FilterBank = 0;
	can1_filter_init.FilterFIFOAssignment = CAN_RX_FIFO0;
	can1_filter_init.FilterIdHigh = 0x0123 << 5;
	can1_filter_init.FilterIdLow = 0x0000;
	can1_filter_init.FilterMaskIdHigh = 0x04FF << 5;
	can1_filter_init.FilterMaskIdLow = 0x0000;
	can1_filter_init.FilterMode = CAN_FILTERMODE_IDMASK;
	//can1_filter_init.FilterMode = CAN_FILTERMODE_IDLIST;
	can1_filter_init.FilterScale = CAN_FILTERSCALE_32BIT;

	if (HAL_CAN_ConfigFilter(&hcan1, &can1_filter_init) != HAL_OK) {
		//Error_handler();
		char buffer[50];
		sprintf(buffer, "CAN1 Error\r\n");
		print2uart(buffer);
	}

}

void CAN2_Filter_Config(void) {
	CAN_FilterTypeDef can2_filter_init;
	can2_filter_init.SlaveStartFilterBank = 14;
	can2_filter_init.FilterActivation = ENABLE;
	can2_filter_init.FilterBank = 14;
	can2_filter_init.FilterFIFOAssignment = CAN_RX_FIFO0;
	can2_filter_init.FilterIdHigh = 0x0234 << 5;
	can2_filter_init.FilterIdLow = 0x0000;
	can2_filter_init.FilterMaskIdHigh = 0x0FFF << 5;
	can2_filter_init.FilterMaskIdLow = 0x0000;
	can2_filter_init.FilterMode = CAN_FILTERMODE_IDMASK;
	//	can2_filter_init.FilterMode = CAN_FILTERMODE_IDLIST;
	can2_filter_init.FilterScale = CAN_FILTERSCALE_32BIT;

	if (HAL_CAN_ConfigFilter(&hcan2, &can2_filter_init) != HAL_OK) {
		//Error_handler();
		char buffer[50];
		sprintf(buffer, "CAN1 Error\r\n");
		print2uart(buffer);
	}

}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
	uint64_pack rx_msg;
	char buffer[100];
	if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, rx_msg.bytearray)
			!= HAL_OK) {
		//Error_handler();
		snprintf(buffer, sizeof(buffer), "\t\t\t\t\t\t==>\t\t\Error !\n\r");
		print2uart(buffer);
	} else {
		switch (rx_msg.payloadId) {
		case 1:
			// Add the message to task1_rx_queue
			task1_rx_queue.push(rx_msg);
			snprintf(buffer, sizeof(buffer),
					"RxFifo0MsgPendingCallback: ID=%d, Data=%d pushed to queue 1\n\r",
					rx_msg.targetTaskId, rx_msg.payloadId);
			print2uart(buffer);
			break;
		case 2:
			task2_rx_queue.push(rx_msg);
			snprintf(buffer, sizeof(buffer),
					"RxFifo0MsgPendingCallback: ID=%d, Data=%d pushed to queue 2\n\r",
					rx_msg.targetTaskId, rx_msg.payloadId);
			print2uart(buffer);
			// Add the message to task2_rx_queue
			break;
		default:
			break;
		}
	}
}
void HAL_CAN_RxFifo1MsgPendingCallback(CAN_HandleTypeDef *hcan) {
	uint8_t rcvd_msg[8];

	char buffer[100];

	if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO1, &RxHeader, rcvd_msg)
			!= HAL_OK) {
		//Error_handler();
		sprintf(buffer, "\t\t\t\t\t\t==>\t\t\Error !\r\n");

	}

	//This is data frame sent by n1 to n2
	sprintf(buffer,
			"\t\t\t\t\t\t==>\t\t\RxFifo1: Message with ID=0x%x received : \"%s\"\r\n",
			RxHeader.StdId, rcvd_msg);
	print2uart(buffer);

}

//Print to UART function
void print2uart(char *message) {
	size_t length;
	for (length = 0; length < 1024; length++) {
		if (message[length] == '\0')
			break;
		else
			uart_tx_queue.push(message[length]);
	}
}

