#ifndef __MAIN_H
#define __MAIN_H

#include <stdint.h>

#define GEAR_RATIO        42

#define NUM_SWITCHES      4
#define NUM_MOTORS        2

#define MOTOR_FWD         L6470_DIR_REV_ID
#define MOTOR_REV         L6470_DIR_FWD_ID

#define MOTOR_STEP        2000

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
} motorL6470Addr;

void Motor_Status_Handler(uint8_t swNum);

void GPIO_Limit_Switch_Init();
void GPIO_Polling_Init();
void GPIO_LED_Init();
void GPIO_IT_Init();

extern volatile uint8_t switchStatus[NUM_SWITCHES];

#endif