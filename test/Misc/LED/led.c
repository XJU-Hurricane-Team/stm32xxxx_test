#include "led.h"
#include "FreeRTOS.h"
#include "logger.h"
#include "main.h"
#include "projdefs.h"
#include "stm32g4xx_hal_def.h"
#include "task.h"


#define LED_TASK_STACK_WORDS 256U

#define LOG_TAG "LED_TASK"

static StackType_t task_stack_buffer[LED_TASK_STACK_WORDS];
static StaticTask_t task_tcb_buffer;

void led_task(void *parameter);

void led_init(void) {
  xTaskCreateStatic(led_task, "led_task", LED_TASK_STACK_WORDS, NULL, 1,
                    task_stack_buffer, &task_tcb_buffer);
}

void led_task(void *parameter) {
  UNUSED(parameter);
led:
  LED1_Toggle();
  // LOGT_I("led toggle");
  vTaskDelay(pdMS_TO_TICKS(500));
  goto led;
}