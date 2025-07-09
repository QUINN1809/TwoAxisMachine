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
#include "main.h"
#include "example.h"
#include "example_usart.h"
#include "xnucleoihm02a1.h"

//#define TIGHT_POLL
//#define INTERRUPT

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

volatile uint8_t switchStatus[NUM_SWITCHES] = {SW_INACTIVE};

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
    
    /* GPIO initializations */
    #ifdef TIGHT_POLLING
      GPIO_Polling_Init();
    #endif

    #ifdef INTERRUPT
      GPIO_IT_Init();
    #endif

    GPIO_Limit_Switch_Init();
    GPIO_LED_Init();

    /* Exercise 5.1 */
    #ifdef TIGHT_POLL
      GPIO_Switch_Init();
      bool ledState = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_8);
    #endif

    L6470_Run(MOTOR_xAXIS, MOTOR_FWD, 0x3FF);
    L6470_Run(MOTOR_yAXIS, MOTOR_FWD, 0x3FF * GEAR_RATIO);

    ADC_Char();

    while (1)
    {
      for(uint8_t swNum=0; swNum<NUM_SWITCHES; swNum++)
      {
        if(switchStatus[swNum] == SW_ACTIVE)
        {
          Motor_Status_Handler(swNum);
          switchStatus[swNum] = SW_INACTIVE;
        }
      }

      /* Exercise 5.1 */
      #ifdef TIGHT_POLL
        bool temp = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_8);

        /* Check for rising edge */
        if (!ledState && temp)
        {
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
          HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
        }

        ledState = temp;
      #endif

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
      switchStatus[SW_xMAX] = SW_ACTIVE;
      break;

    /* xMIN Limit Switch */
    case GPIO_PIN_8:
      switchStatus[SW_xMIN] = SW_ACTIVE;
      break;

    /* yMAX Limit Switch */
    case GPIO_PIN_9:
      switchStatus[SW_yMAX] = SW_ACTIVE;
      break;

    /* yMIN Limit Switch */
    case GPIO_PIN_10:
      switchStatus[SW_yMIN] = SW_ACTIVE;

      #ifdef INTERRUPT
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
      #endif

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
  }
}

void Motor_Status_Handler(uint8_t swNum)
{
  switch(swNum)
  {
    case SW_xMAX:
      L6470_HardStop(MOTOR_xAXIS);
      L6470_Move(MOTOR_xAXIS, MOTOR_REV, MOTOR_STEP);
      break;

    case SW_xMIN:
      L6470_HardStop(MOTOR_xAXIS);
      L6470_Move(MOTOR_xAXIS, MOTOR_FWD, MOTOR_STEP);
      break;

    case SW_yMAX:
      L6470_HardStop(MOTOR_yAXIS);
      L6470_Move(MOTOR_yAXIS, MOTOR_REV, MOTOR_STEP * GEAR_RATIO);
      break;

    case SW_yMIN:
      L6470_HardStop(MOTOR_yAXIS);
      L6470_Move(MOTOR_yAXIS, MOTOR_FWD, MOTOR_STEP * GEAR_RATIO);
      break;

    default:
      break;
  }
}

void GPIO_Limit_Switch_Init()
{
  /* Enable clocks */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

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

void GPIO_Polling_Init()
{
  __HAL_RCC_GPIOB_CLK_ENABLE();

  GPIO_InitTypeDef GPIO_InitStruct_1 = {0};
  GPIO_InitStruct_1.Pin = GPIO_PIN_8;
  GPIO_InitStruct_1.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct_1.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct_1.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct_1);
}

void GPIO_LED_Init()
{
  __HAL_RCC_GPIOA_CLK_ENABLE();

  GPIO_InitTypeDef GPIO_InitStruct_1 = {0};
  GPIO_InitStruct_1.Pin = GPIO_PIN_8;
  GPIO_InitStruct_1.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct_1.Pull = GPIO_NOPULL;
  GPIO_InitStruct_1.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct_1);
}

void GPIO_IT_Init()
{
  __HAL_RCC_GPIOB_CLK_ENABLE();

  GPIO_InitTypeDef GPIO_InitStruct_1 = {0};
  GPIO_InitStruct_1.Pin = GPIO_PIN_10;
  GPIO_InitStruct_1.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct_1.Pull = GPIO_NOPULL;
  GPIO_InitStruct_1.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct_1);
}

void ADC_Char()
{
  uint32_t adc_val; 

  MX_ADC1_Init();
  HAL_ADC_Start(&hadc1);

  while (1){
     MX_ADC1_Init();
     HAL_ADC_Start(&hadc1);
     
    adc_val = HAL_ADC_GetValue(&hadc1);
    char str[20];
    sprintf(str, "%d", adc_val);
    USART_Transmit(&huart2, "\n\r");
    USART_Transmit(&huart2, str);
    HAL_Delay(1000);
    adc_val =0;
  }
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/