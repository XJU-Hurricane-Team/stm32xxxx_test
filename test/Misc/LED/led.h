#include "main.h"

#define LED0(x) do{ x ?\
    HAL_GPIO_WritePin(LED0_GPIO_Port, LED0_Pin, GPIO_PIN_SET);\
    :\
    HAL_GPIO_WritePin(LED0_GPIO_Port, LED0_Pin, GPIO_PIN_RESET);\
}while(0)

#define LED1(x) do{ x ?\
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);\
    :\
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);\
}while(0)

#define LED2(x) do{ x ?\
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);\
    :\
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);\
}while(0)

#define LED3(x) do{ x ?\
    HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET);\
    :\
    HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);\
}while(0)

#define LED0_Toggle() do{ HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin); }while(0)
#define LED1_Toggle() do{ HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin); }while(0)
#define LED2_Toggle() do{ HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin); }while(0)
#define LED3_Toggle() do{ HAL_GPIO_TogglePin(LED3_GPIO_Port, LED3_Pin); }while(0)

void led_init(void);