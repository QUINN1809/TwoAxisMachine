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
  //BSP_Init();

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

    while (1)
    {
      /* Update Motor Speeds */
      Motor_ControlSpeed(MOTOR_xAXIS);
      Motor_ControlSpeed(MOTOR_yAXIS);

      /* Handle Events from Limit Switches */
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

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  switch (GPIO_Pin)
  {
    /* xMAX Limit Switch */
    case GPIO_PIN_7:
      switchStatus[SW_xMAX] = true;
      break;

    /* xMIN Limit Switch */
    case GPIO_PIN_8:
      switchStatus[SW_xMIN] = true;
      break;

    /* yMAX Limit Switch */
    case GPIO_PIN_9:
      switchStatus[SW_yMAX] = true;
      break;

    /* yMIN Limit Switch */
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

void Motor_StatusHandler(uint8_t swNum)
{
  /* Back Motor Away from the Limit Switch */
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

  /* Clear Status Flag */
  switchStatus[swNum] = false;
}

void Motor_ControlSpeed(uint8_t motorNum)
{
  /* If Motor is Busy Abort Transaction */
  if(motorBusy[motorNum])
  {
    if(Motor_GetBusy(motorNum))
    {
      return;
    }

    /* Clear Status*/
    motorBusy[motorNum] = false;
  }

  /* Move Motor by Finite Number of Steps */
  int32_t motorSpeed = ADC_GetVal(motorNum);
  uint8_t motorDir = (motorSpeed > 0) ? MOTOR_FWD : MOTOR_REV;
  L6470_Run(motorNum, motorDir, abs(motorSpeed));
}

bool Motor_GetBusy(uint8_t motorNum)
{
  /* Return Whether Motor is Currently Performing a Task */
  return !(L6470_GetStatus(motorNum) & STATUS_BUSY_MASK);
}

void GPIO_LimitSwitchInit()
{
  /* Enable clocks */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /* Enable Interrupt Line */
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

  /* X-axis Maximum Switch */
  GPIO_InitTypeDef GPIO_InitStruct_1 = {0};
  GPIO_InitStruct_1.Pin = GPIO_PIN_10;
  GPIO_InitStruct_1.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct_1.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_1.Speed = GPIO_SPEED_FREQ_LOW;

  /* X-axis Minimum Switch */
  GPIO_InitTypeDef GPIO_InitStruct_2 = {0};
  GPIO_InitStruct_2.Pin = GPIO_PIN_8;
  GPIO_InitStruct_2.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct_2.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_2.Speed = GPIO_SPEED_FREQ_LOW;

  /* Y-axis Maximum Switch */
  GPIO_InitTypeDef GPIO_InitStruct_3 = {0};
  GPIO_InitStruct_3.Pin = GPIO_PIN_9;
  GPIO_InitStruct_3.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct_3.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_3.Speed = GPIO_SPEED_FREQ_LOW;

  /* Y-axis Minimum Switch */
  GPIO_InitTypeDef GPIO_InitStruct_4 = {0};
  GPIO_InitStruct_4.Pin = GPIO_PIN_7;
  GPIO_InitStruct_4.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct_4.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_4.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct_1);
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct_2);
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct_3);
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct_4);
}

void GPIO_LEDInit()
{
  /* Enable Port A Clock */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* Configure LED GPIO */
  GPIO_InitTypeDef GPIO_InitStruct_1 = {0};
  GPIO_InitStruct_1.Pin = GPIO_PIN_8;
  GPIO_InitStruct_1.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct_1.Pull = GPIO_NOPULL;
  GPIO_InitStruct_1.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct_1);
}

void GPIO_ADCInit()
{
  /* Enable ADC1 */
  __ADC1_CLK_ENABLE();
  MX_ADC1_Init();

  /* Configure Analog GPIO */
  GPIO_InitTypeDef  GPIO_InitStruct;
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;

  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

int32_t ADC_GetVal(int32_t adcNum)
{
  char msg[6];
  uint32_t adc_val;

  /* ADC1 Config */
  ADC_ChannelConfTypeDef sConfig;
  sConfig.Rank = 1;
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;

  /* Assign ADC1 Channel and ADC_val Scaler */
  if(adcNum == MOTOR_xAXIS)
  {
    adc_val = 1;
    sConfig.Channel = ADC_CHANNEL_0;
  }
  else if(adcNum == MOTOR_yAXIS)
  {
    adc_val = GEAR_RATIO;
    sConfig.Channel = ADC_CHANNEL_1;
  }

  /* Config ADC1 input */
  HAL_ADC_ConfigChannel(&hadc1, &sConfig);

  /* Poll ADC for Measurement */
  HAL_ADC_Start(&hadc1);
  HAL_ADC_PollForConversion(&hadc1, 10);
  adc_val = adc_val * HAL_ADC_GetValue(&hadc1);

  /* Print ADC Value */
  sprintf(msg, "%lu", adc_val);
  USART_Transmit(&huart2, "\n\r");
  USART_Transmit(&huart2, msg);

  return adc_val;
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/