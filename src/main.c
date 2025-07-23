/**
  ******************************************************************************
  * File Name          : main.c
  * Date               : 09/10/2014 11:13:03
  * Description        : Main program body
  ******************************************************************************
  *
  * COPYRIGHT(c) 2014 STMicroelectronics
  *
  * Redistribution and use in source and binary forms, with or without modification,
  * are permitted provided that the following conditions are met:
  *   1. Redistributions of source code must retain the above copyright notice,
  *      this list of conditions and the following disclaimer.
  *   2. Redistributions in binary form must reproduce the above copyright notice,
  *      this list of conditions and the following disclaimer in the documentation
  *      and/or other materials provided with the distribution.
  *   3. Neither the name of STMicroelectronics nor the names of its contributors
  *      may be used to endorse or promote products derived from this software
  *      without specific prior written permission.
  *
  * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
  * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
  * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
  * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
  * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
  * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
  * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
  * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
  *
  ******************************************************************************
  */

#include <stdbool.h>
#include <stdlib.h>

#include "main.h"
#include "example.h"
#include "example_usart.h"
#include "xnucleoihm02a1.h"

#define MICROSTEPPING_MOTOR_USART_EXAMPLE    //!< Uncomment to performe the USART example
//#define MICROSTEPPING_MOTOR_EXAMPLE        //!< Uncomment to performe the standalone example
#if ((defined (MICROSTEPPING_MOTOR_EXAMPLE)) && (defined (MICROSTEPPING_MOTOR_USART_EXAMPLE)))
  #error "Please select an option only!"
#elif ((!defined (MICROSTEPPING_MOTOR_EXAMPLE)) && (!defined (MICROSTEPPING_MOTOR_USART_EXAMPLE)))
  #error "Please select an option!"
#endif

#if (defined (MICROSTEPPING_MOTOR_USART_EXAMPLE) && (!defined (NUCLEO_USE_USART)))
  #error "Please define "NUCLEO_USE_USART" in "stm32fxxx_x-nucleo-ihm02a1.h"!"
#endif

bool motorBusy[NUM_MOTORS] = {false};
volatile bool switchStatus[NUM_SWITCHES] = {false};

int main(void)
{
  /* Board initialization */
  NUCLEO_Board_Init();
  BSP_Init();

  #ifdef NUCLEO_USE_USART
    USART_TxWelcomeMessage();
    USART_Transmit(&huart2, " X-CUBE-SPN2 v1.0.0\n\r");
  #endif
  
  #if defined (MICROSTEPPING_MOTOR_EXAMPLE)
    /* Perform a batch commands for X-NUCLEO-IHM02A1 */
    MicrosteppingMotor_Example_01();

    while (1);
  #elif defined (MICROSTEPPING_MOTOR_USART_EXAMPLE)

    /* More inits */
    Fill_L6470_DaisyChainMnemonic();
    Motor_Param_Reg_Init();

    /* Enable GPIOs */
    GPIO_LimitSwitchInit();
    GPIO_LEDInit();
    GPIO_ADCInit();

    /* ADC test */
    while(0)
    {
      char msg[6];
      uint32_t adcVal = ADC_GetVal(MOTOR_xAXIS);

      /* Print ADC value */
      sprintf(msg, "%lu", adcVal);
      USART_Transmit(&huart2, "\n\rADC X-Axis: ");
      USART_Transmit(&huart2, msg);

      adcVal = ADC_GetVal(MOTOR_yAXIS);

      /* Print ADC value */
      sprintf(msg, "%lu", adcVal);
      USART_Transmit(&huart2, "\n\rADC Y-Axis: ");
      USART_Transmit(&huart2, msg);

      HAL_Delay(500);
    }

    while (1)
    {
      /* Update motor speed */
      Motor_ControlSpeed(MOTOR_xAXIS);
      Motor_ControlSpeed(MOTOR_yAXIS);

      /* Handle events from limit switches */
      for(uint8_t swNum=0; swNum < NUM_SWITCHES; swNum++)
      {
        if(switchStatus[swNum])
        {
          Motor_StatusHandler(swNum);
        }
      }

      /* Check if any Application Command for L6470 has been entered by USART */
      USART_CheckAppCmd();
    }
  #endif
}


/*
 * Execute Interrupt Service Routines:
 *  - Inputs(GPIO_Pin: Interrupt pin)
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  switch (GPIO_Pin)
  {
    /* X-max limit switch */
    case GPIO_PIN_7:
      switchStatus[SW_xMAX] = true;
      break;

    /* X-min limit switch */
    case GPIO_PIN_8:
      switchStatus[SW_xMIN] = true;
      break;

    /* Y-max limit switch */
    case GPIO_PIN_9:
      switchStatus[SW_yMAX] = true;
      break;

    /* Y-min limit switch */
    case GPIO_PIN_10:
      switchStatus[SW_yMIN] = true;
      break;

    case GPIO_PIN_13:
      BSP_EmergencyStop();
      break;

    case L6470_nBUSY_SYNC_GPIO_PIN:
      BSP_L6470_BusySynchEventManager();
      break;

    case L6470_nFLAG_GPIO_PIN:
      BSP_L6470_FlagEventManager();
      break;

    default:
      break;
  }
}


/*
 * Handles Event Raised by Limit Switches
 *  - Inputs(swNum: Limit switch identifier)
 */
void Motor_StatusHandler(uint8_t swNum)
{
  /* Move motor away from the limit switch */
  /* Set motorBusy status */
  switch(swNum)
  {
    case SW_xMAX:
      L6470_HardStop(MOTOR_xAXIS);
      L6470_Move(MOTOR_xAXIS, MOTOR_REV, MOTOR_STEP);
      motorBusy[MOTOR_xAXIS] = true;
      break;

    case SW_xMIN:
      L6470_HardStop(MOTOR_xAXIS);
      L6470_Move(MOTOR_xAXIS, MOTOR_FWD, MOTOR_STEP);
      motorBusy[MOTOR_xAXIS] = true;
      break;

    case SW_yMAX:
      L6470_HardStop(MOTOR_yAXIS);
      L6470_Move(MOTOR_yAXIS, MOTOR_REV, MOTOR_STEP * GEAR_RATIO);
      motorBusy[MOTOR_yAXIS] = true;
      break;

    case SW_yMIN:
      L6470_HardStop(MOTOR_yAXIS);
      L6470_Move(MOTOR_yAXIS, MOTOR_FWD, MOTOR_STEP * GEAR_RATIO);
      motorBusy[MOTOR_yAXIS] = true;
      break;

    default:
      return;
  }

  /* Clear status flag */
  switchStatus[swNum] = false;
}


/*
 * Set the Stepper Motor Speed
 *  - Inputs(motorNum: Stepper motor identifier)
 */
void Motor_ControlSpeed(uint8_t motorNum)
{
  /* If motor is busy abort transaction */
  if(motorBusy[motorNum])
  {
    if(Motor_GetBusy(motorNum))
    {
      return;
    }

    /* Clear status flag */
    motorBusy[motorNum] = false;
  }

  /* Move motor by finite number of steps */
  int32_t motorSpeed = ADC_MotorSpeedConv(ADC_GetVal(motorNum), motorNum);
  uint8_t motorDir = (motorSpeed > 0) ? MOTOR_FWD : MOTOR_REV;

  /* Print motor speed value */
  char msg[12];
  sprintf(msg, "%lu", motorSpeed);
  if(motorNum == MOTOR_xAXIS)
  {
    USART_Transmit(&huart2, "\n\rMotor Y-Axis: ");
  }
  else
  {
    USART_Transmit(&huart2, "\n\rMotor X-Axis: ");
  }
  USART_Transmit(&huart2, msg);

  L6470_Run(motorNum, motorDir, abs(motorSpeed));
}


/*
 * Read Busy Status from the L6470:
 *  - Inputs(motorNum: Stepper motor identifier)
 *  - Outputs(busyStatus: Is motor is currently performing a task)
 */
bool Motor_GetBusy(uint8_t motorNum)
{
  return !(L6470_GetStatus(motorNum) & STATUS_BUSY_MASK);
}


/*
 * Initialize the Limit Switch Interrupt Pins
 */
void GPIO_LimitSwitchInit()
{
  /* Enable clocks */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /* Enable interrupt line */
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

  /* Y-min limit switch */
  GPIO_InitTypeDef GPIO_InitStruct_B10 = {0};
  GPIO_InitStruct_B10.Pin = GPIO_PIN_10;
  GPIO_InitStruct_B10.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct_B10.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_B10.Speed = GPIO_SPEED_FREQ_LOW;

  /* Y-max limit switch */
  GPIO_InitTypeDef GPIO_InitStruct_A9 = {0};
  GPIO_InitStruct_A9.Pin = GPIO_PIN_9;
  GPIO_InitStruct_A9.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct_A9.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_A9.Speed = GPIO_SPEED_FREQ_LOW;

  /* X-min limit switch */
  GPIO_InitTypeDef GPIO_InitStruct_B8 = {0};
  GPIO_InitStruct_B8.Pin = GPIO_PIN_8;
  GPIO_InitStruct_B8.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct_B8.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_B8.Speed = GPIO_SPEED_FREQ_LOW;

  /* X-max limit switch */
  GPIO_InitTypeDef GPIO_InitStruct_C7 = {0};
  GPIO_InitStruct_C7.Pin = GPIO_PIN_7;
  GPIO_InitStruct_C7.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct_C7.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_C7.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct_B10);
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct_B8);
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct_A9);
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct_C7);
}


/*
 * Initialize the LED Output Pin
 */
void GPIO_LEDInit()
{
  /* Enable port A clock */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* Configure LED GPIO */
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}


/*
 * Initialize the Analog Input Pins
 */
void GPIO_ADCInit()
{
  /* Enable ADC1 */
  __ADC1_CLK_ENABLE();
  MX_ADC1_Init();

  /* X-axis potentiometer */
  GPIO_InitTypeDef  GPIO_InitStruct_A0;
  GPIO_InitStruct_A0.Pin = GPIO_PIN_0;
  GPIO_InitStruct_A0.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct_A0.Pull = GPIO_NOPULL;

  /* Y-axis potentiometer */
  GPIO_InitTypeDef  GPIO_InitStruct_A1;
  GPIO_InitStruct_A1.Pin = GPIO_PIN_1;
  GPIO_InitStruct_A1.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct_A1.Pull = GPIO_NOPULL;

  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct_A0);
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct_A1);
}


/*
 * Read Value from an ADC:
 *  - Inputs(motorNum: Stepper motor identifier)
 *  - Outputs(adcVal: ADC value from associated stepper motor)
 */
uint32_t ADC_GetVal(uint8_t motorNum)
{
  uint32_t adcVal;

  /* ADC1 config */
  ADC_ChannelConfTypeDef sConfig;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  sConfig.Channel = (motorNum == MOTOR_xAXIS) ? ADC_CHANNEL_0 : ADC_CHANNEL_1;

  /* Configure ADC1 input */
  HAL_ADC_ConfigChannel(&hadc1, &sConfig);

  /* Poll ADC for measurement */
  HAL_ADC_Start(&hadc1);
  HAL_ADC_PollForConversion(&hadc1, 10);
  adcVal = HAL_ADC_GetValue(&hadc1);

  return adcVal;
}


/*
 * Map an ADC Value to a Biased Motor Speed Value:
 *  - Inputs(adcVal: Value from ADC)
 *  - Outputs(motorSpeed: Mapped motor speed value)
 */
int32_t ADC_MotorSpeedConv(uint32_t adcVal, uint8_t motorNum)
{
  int32_t motorSpeed = 0;

  /* Mapped value is centred at 0 with a dead island in the middle of the range */
  if(adcVal < (ADC_MAX * 3) / 8)
  {
    motorSpeed = adcVal - (ADC_MAX * 3) / 8;
  }
  else if(adcVal > (ADC_MAX * 5) / 8)
  {
    motorSpeed = adcVal - (ADC_MAX * 5) / 8;
  }

  /* Apply scalar multiplier to mapped value */
  uint8_t speedScale = (motorNum == MOTOR_xAXIS) ? MOTOR_SPEED_SCALE : MOTOR_SPEED_SCALE * GEAR_RATIO;
  return motorSpeed * speedScale;
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/