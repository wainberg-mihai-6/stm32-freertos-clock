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
#include "tm1637.h"
#include "lcd.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum {
	STATE_CLOCK_NORMAL, STATE_SET_TIME, STATE_STOPWATCH, STATE_SET_ALARM,
} SystemState_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
extern TM1637_HandleTypeDef disp_time;
extern TM1637_HandleTypeDef disp_stopwatch;
extern LCD_HandleTypeDef lcd_dashboard;
extern RTC_HandleTypeDef hrtc;
RTC_TimeTypeDef current_time;
RTC_DateTypeDef current_date;
SystemState_t current_state = STATE_CLOCK_NORMAL;
extern volatile uint16_t active_button;

uint32_t stopwatch_ms = 0;
uint8_t stopwatch_running = 0;  //0=paused, 1=running

uint8_t edit_hours = 0;
uint8_t edit_minutes = 0;
uint8_t edit_cursor = 0; //0=hours editing, 1=minutes editing

extern TIM_HandleTypeDef htim3;    //timer buzzer

uint8_t alarm_hours = 7;
uint8_t alarm_minutes = 0;
uint8_t alarm_enabled = 0;     //0=off, 1=on
uint8_t alarm_ringing = 0;   //1=alarm ringing now

/* USER CODE END Variables */
/* Definitions for MainTask */
osThreadId_t MainTaskHandle;
const osThreadAttr_t MainTask_attributes = { .name = "MainTask", .stack_size =
		128 * 4, .priority = (osPriority_t) osPriorityNormal, };
/* Definitions for DisplayTask */
osThreadId_t DisplayTaskHandle;
const osThreadAttr_t DisplayTask_attributes =
		{ .name = "DisplayTask", .stack_size = 128 * 4, .priority =
				(osPriority_t) osPriorityBelowNormal, };
/* Definitions for InputTask */
osThreadId_t InputTaskHandle;
const osThreadAttr_t InputTask_attributes = { .name = "InputTask", .stack_size =
		128 * 4, .priority = (osPriority_t) osPriorityAboveNormal, };
/* Definitions for BuzzerTask */
osThreadId_t BuzzerTaskHandle;
const osThreadAttr_t BuzzerTask_attributes = { .name = "BuzzerTask",
		.stack_size = 128 * 4, .priority = (osPriority_t) osPriorityNormal, };

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartMainTask(void *argument);
void StartDisplayTask(void *argument);
void StartInputTask(void *argument);
void StartBuzzerTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
 * @brief  FreeRTOS initialization
 * @param  None
 * @retval None
 */
void MX_FREERTOS_Init(void) {
	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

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
	/* creation of MainTask */
	MainTaskHandle = osThreadNew(StartMainTask, NULL, &MainTask_attributes);

	/* creation of DisplayTask */
	DisplayTaskHandle = osThreadNew(StartDisplayTask, NULL,
			&DisplayTask_attributes);

	/* creation of InputTask */
	InputTaskHandle = osThreadNew(StartInputTask, NULL, &InputTask_attributes);

	/* creation of BuzzerTask */
	BuzzerTaskHandle = osThreadNew(StartBuzzerTask, NULL,
			&BuzzerTask_attributes);

	/* USER CODE BEGIN RTOS_THREADS */
	/* add threads, ... */
	/* USER CODE END RTOS_THREADS */

	/* USER CODE BEGIN RTOS_EVENTS */
	/* add events, ... */
	/* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartMainTask */
/**
 * @brief  Function implementing the MainTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartMainTask */
void StartMainTask(void *argument) {
	/* USER CODE BEGIN StartMainTask */
	uint32_t last_tick = HAL_GetTick();
	/* Infinite loop */
	for (;;) {
		HAL_RTC_GetTime(&hrtc, &current_time, RTC_FORMAT_BIN);
		HAL_RTC_GetDate(&hrtc, &current_date, RTC_FORMAT_BIN);

		uint32_t now = HAL_GetTick();
		if (stopwatch_running) {
			stopwatch_ms += now - last_tick;
		}
		last_tick = now;

		if (alarm_enabled && !alarm_ringing && current_time.Hours == alarm_hours
				&& current_time.Minutes == alarm_minutes
				&& current_time.Seconds == 0) {
			alarm_ringing = 1;
		}
		osDelay(100);
	}
	/* USER CODE END StartMainTask */
}

/* USER CODE BEGIN Header_StartDisplayTask */
/**
 * @brief Function implementing the DisplayTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDisplayTask */
void StartDisplayTask(void *argument) {
	/* USER CODE BEGIN StartDisplayTask */
	uint8_t colon_state = 0;
	uint8_t blink_counter = 0;


	SystemState_t last_lcd_state = (SystemState_t) 0xFF;
	uint8_t last_edit_cursor = 0xFF;
	uint8_t last_sw_running = 0xFF;
	uint8_t last_alarm_enabled = 0xFF;
	uint8_t last_alarm_ringing = 0xFF;
	for (;;) {
		blink_counter++;
		if (blink_counter >= 5) {
			colon_state = !colon_state;
			blink_counter = 0;
		}

		//Main display, it blinks while editing alarm or clock
		if (current_state == STATE_SET_TIME
				|| current_state == STATE_SET_ALARM) {
			uint8_t show_hours;
			if (edit_cursor == 0) {
			    show_hours = colon_state;
			} else {
			    show_hours = 1;
			}

			uint8_t show_minutes;
			if (edit_cursor == 1) {
			    show_minutes = colon_state;
			} else {
			    show_minutes = 1;
			}

			TM1637_DisplayTimeBlink(&disp_time, edit_hours, edit_minutes,
					show_hours, show_minutes);
		} else {
			TM1637_DisplayTime(&disp_time, current_time.Hours,
					current_time.Minutes, colon_state);
		}

		//second display, stopwatch
		uint32_t total_seconds = stopwatch_ms / 1000;
		uint8_t sw_minutes = (total_seconds / 60) % 100;
		uint8_t sw_seconds = total_seconds % 60;
		TM1637_DisplayTime(&disp_stopwatch, sw_minutes, sw_seconds, 1);

		//LCD menu, it updates only when the state changes or there is new data
		if (current_state != last_lcd_state || edit_cursor != last_edit_cursor
				|| stopwatch_running != last_sw_running
				|| alarm_enabled != last_alarm_enabled
				|| alarm_ringing != last_alarm_ringing) {
			last_lcd_state = current_state;
			last_edit_cursor = edit_cursor;
			last_sw_running = stopwatch_running;
			last_alarm_enabled = alarm_enabled;
			last_alarm_ringing = alarm_ringing;

			if (alarm_ringing) {
				LCD_SetCursor(&lcd_dashboard, 0, 0);
				LCD_Print(&lcd_dashboard, "     ALARM!    ");
				LCD_SetCursor(&lcd_dashboard, 1, 0);
				LCD_Print(&lcd_dashboard, "Press any button");
			} else if (current_state == STATE_CLOCK_NORMAL) {
				LCD_SetCursor(&lcd_dashboard, 0, 0);
				LCD_Print(&lcd_dashboard, "Mode: CLOCK    ");
				LCD_SetCursor(&lcd_dashboard, 1, 0);
				if (alarm_enabled) {
					char line2[17] = "ALM 00:00 [ON]  ";
					line2[4] = '0' + (alarm_hours / 10);
					line2[5] = '0' + (alarm_hours % 10);
					line2[7] = '0' + (alarm_minutes / 10);
					line2[8] = '0' + (alarm_minutes % 10);
					LCD_Print(&lcd_dashboard, line2);
				} else {
					LCD_Print(&lcd_dashboard, "ALM: OFF [B4]    ");
				}
			} else if (current_state == STATE_SET_TIME) {
				LCD_SetCursor(&lcd_dashboard, 0, 0);
				LCD_Print(&lcd_dashboard,
						edit_cursor == 0 ?
								"Edit: HOURS    " : "Edit: MINUTES    ");
				LCD_SetCursor(&lcd_dashboard, 1, 0);
				LCD_Print(&lcd_dashboard,
						edit_cursor == 0 ?
								"B2/3:+/- B4:->" : "B2/3:+/- B4:OK");
			} else if (current_state == STATE_SET_ALARM) {
				LCD_SetCursor(&lcd_dashboard, 0, 0);
				LCD_Print(&lcd_dashboard,
						edit_cursor == 0 ?
								"Alarm: HOURS    " : "Alarm: MINUTES    ");
				LCD_SetCursor(&lcd_dashboard, 1, 0);
				LCD_Print(&lcd_dashboard,
						edit_cursor == 0 ?
								"B2/3:+/- B4:->" : "B2/3:+/- B4:OK");
			} else if (current_state == STATE_STOPWATCH) {
				LCD_SetCursor(&lcd_dashboard, 0, 0);
				LCD_Print(&lcd_dashboard, "Mode: STOPWATCH ");
				LCD_SetCursor(&lcd_dashboard, 1, 0);
				LCD_Print(&lcd_dashboard,
						stopwatch_running ?
								"B2:Pause B3:00" : "B2:Start B3:00");
			}
		}

		osDelay(100);
	}
	/* USER CODE END StartDisplayTask */
}

/* USER CODE BEGIN Header_StartInputTask */
/**
 * @brief Function implementing the InputTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartInputTask */
void StartInputTask(void *argument) {
	/* USER CODE BEGIN StartInputTask */
	/* Infinite loop */
	for (;;) {
		if (active_button != 0) {
			uint16_t button = active_button;
			active_button = 0;

			//any button stops the alarm
			if (alarm_ringing) {
				alarm_ringing = 0;
				osDelay(50);
				continue;
			}

			//Button 1: clock -> set time -> set alarm -> stopwatch -> clock)
			if (button == GPIO_PIN_0) {
				if (current_state == STATE_CLOCK_NORMAL) {
					current_state = STATE_SET_TIME;
					edit_hours = current_time.Hours;
					edit_minutes = current_time.Minutes;
					edit_cursor = 0;
				} else if (current_state == STATE_SET_TIME) {
					current_state = STATE_SET_ALARM;
					edit_hours = alarm_hours;
					edit_minutes = alarm_minutes;
					edit_cursor = 0;
				} else if (current_state == STATE_SET_ALARM) {
					current_state = STATE_STOPWATCH;
				} else {
					current_state = STATE_CLOCK_NORMAL;
				}
			}
			//Button 4 turns off or on the alarm
			else if (current_state == STATE_CLOCK_NORMAL && button == GPIO_PIN_3) {
				alarm_enabled = !alarm_enabled;
			}
			//editing in set time or set alarm
			else if (current_state == STATE_SET_TIME
					|| current_state == STATE_SET_ALARM) {
				if (button == GPIO_PIN_1) {
					if (edit_cursor == 0)
						edit_hours = (edit_hours + 1) % 24;
					else
						edit_minutes = (edit_minutes + 1) % 60;
				} else if (button == GPIO_PIN_2) {
					if (edit_cursor == 0)
						edit_hours = (edit_hours == 0) ? 23 : (edit_hours - 1);
					else
						edit_minutes =
								(edit_minutes == 0) ? 59 : (edit_minutes - 1);
				} else if (button == GPIO_PIN_3) {
					if (edit_cursor == 0) {
						edit_cursor = 1; //changing from hours to minutes
					} else {
						if (current_state == STATE_SET_TIME) {
							RTC_TimeTypeDef new_time = { 0 };
							new_time.Hours = edit_hours;
							new_time.Minutes = edit_minutes;
							new_time.Seconds = 0;
							HAL_RTC_SetTime(&hrtc, &new_time, RTC_FORMAT_BIN);
						} else {
							alarm_hours = edit_hours;
							alarm_minutes = edit_minutes;
							alarm_enabled = 1;
						}
						current_state = STATE_CLOCK_NORMAL;
					}
				}
			}
			//control stopwatch
			else if (current_state == STATE_STOPWATCH) {
				if (button == GPIO_PIN_1)
					stopwatch_running = !stopwatch_running;
				else if (button == GPIO_PIN_2) {
					stopwatch_running = 0;
					stopwatch_ms = 0;
				}
			}
		}

		osDelay(50);
	}
}
/* USER CODE END StartInputTask */

/* USER CODE BEGIN Header_StartBuzzerTask */
/**
 * @brief Function implementing the BuzzerTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartBuzzerTask */
void StartBuzzerTask(void *argument) {
	/* USER CODE BEGIN StartBuzzerTask */
	/* Infinite loop */
	for (;;) {
		if (alarm_ringing) {
			HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
			osDelay(150);
			HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
			osDelay(150);
			HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
			osDelay(150);
			HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
			osDelay(550);
		} else {
			HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
			osDelay(100);
		}
	}
	/* USER CODE END StartBuzzerTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

