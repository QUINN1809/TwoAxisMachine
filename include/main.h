#ifndef __MAIN_H
#define __MAIN_H

#include <stdint.h>

#define TIGHT_POLL
#define NUM_SWITCHES      4
#define NUM_MOTORS        2

typedef enum{
  SW_xMAX=0,
  SW_xMIN,
  SW_yMAX,
  SW_yMIN
} switchIdentifiers;

typedef enum{
  SW_INACTIVE=0,
  SW_ACTIVE,
} switchStates;

typedef enum{
  MOTOR_xAXIS=0,
  MOTOR_yAXIS,
} motorIdentifiers;

typedef enum{
  MOTOR_STOP=0,
  MOTOR_FORWARD,
  MOTOR_REVERSE
} motorStates;

void Motor_Status_Handler(uint8_t swNum);

void GPIO_Limit_Switch_Init();
void GPIO_Switch_Init();
void GPIO_LED_Init();
void GPIO_IT_Init();

extern volatile uint8_t motorStatus[NUM_MOTORS];
extern volatile uint8_t switchStatus[NUM_SWITCHES];

#endif