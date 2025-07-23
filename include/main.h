#ifndef __MAIN_H
#define __MAIN_H

#include <stdint.h>
#include <stdbool.h>

#define STATUS_BUSY_MASK    0x0002
#define GEAR_RATIO          8 //42

#define NUM_SWITCHES        4
#define NUM_MOTORS          2

#define MOTOR_FWD           L6470_DIR_REV_ID
#define MOTOR_REV           L6470_DIR_FWD_ID

#define ADC_MAX             0xFFF

#define MOTOR_STEP          4000
#define MOTOR_SPEED_SCALE   3

typedef enum{
  SW_xMAX=0,
  SW_xMIN,
  SW_yMAX,
  SW_yMIN
} switchIdentifiers;

typedef enum{
  MOTOR_xAXIS=0,
  MOTOR_yAXIS,
} motorL6470Addr;

void Motor_StatusHandler(uint8_t swNum);
void Motor_ControlSpeed(uint8_t motorNum);
bool Motor_GetBusy(uint8_t motorNum);

void GPIO_LimitSwitchInit(void);
void GPIO_LEDInit(void);
void GPIO_ADCInit(void);

uint32_t ADC_GetVal(uint8_t adcNum);
int32_t ADC_MotorSpeedConv(uint32_t adcVal, uint8_t motorNum);

#endif