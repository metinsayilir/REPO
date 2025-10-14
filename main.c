/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
**************************************************************************************************************
**************************************************************************************************************

--------!!!!! SOME EXPLANATIONS-------------------------------------------------------------------------------

	COMMUTATION STEPS
----------------------------
	A+ B-	C FLOATING
	A+ C-	B FLOATING
	B+ C-	A FLOATING
	B+ A-	C FLOATING
	C+ A-	B FLOATING
	C+ B-	A FLOATING

		  OR

	A+ C-	B FLOATING
	A+ B-	C FLOATING
	C+ B-	A FLOATING
	C+ A-	B FLOATING
	B+ A-	C FLOATING
	B+ C-	A FLOATING


	*** BOTH ARE TRUE COMMUTATION WE ARE GOING TO USE THE FIRST ONE

	AH->TIM1_CH1, AL->GPIO_PC13
	BH->TIM1_CH2, BL->GPIO_PC14
	CH->TIM1_CH3, CL->GPIO_PC15

  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
uint16_t bemfA, bemfB, bemfC; // ADC values for BEMF
uint16_t neutral_voltage = 2048; // Virtual neutral point (Vcc/2 for 12-bit ADC)
uint16_t step = 0, duty, pot;
uint32_t lastcommutation_time = 0;
uint8_t startup_complete = 0;
uint32_t startup_step_time = 100; // Initial startup delay
uint16_t zero_cross_threshold = 50; // Threshold for zero crossing detection
uint8_t zero_cross_detected = 0;
uint32_t last_zero_cross_time = 0;
uint32_t commutation_delay = 0; // Delay after zero cross before commutation
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

void Commutation();
void StartupSequence();
void ReadBEMF();
uint8_t CheckZeroCrossing();
void CalculateCommutationDelay();

uint8_t AH_BL();
uint8_t AH_CL();
uint8_t BH_CL();
uint8_t BH_AL();
uint8_t CH_AL();
uint8_t CH_BL();

uint16_t map(uint16_t data, uint16_t In_min, uint16_t In_max, uint16_t Out_min, uint16_t Out_max);
uint16_t ADC_Read(uint32_t channel);
uint16_t ADC_ReadPot();
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

TIM_HandleTypeDef htim1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM1_Init(void);
static void MX_ADC1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// Zero-crossing detection using ADC readings
void ReadBEMF()
{
    // Read BEMF from ADC channels (you need to configure these)
    bemfA = ADC_Read(ADC_CHANNEL_4); // PA4 for Phase A BEMF
    bemfB = ADC_Read(ADC_CHANNEL_5); // PA5 for Phase B BEMF  
    bemfC = ADC_Read(ADC_CHANNEL_6); // PA6 for Phase C BEMF
}

uint8_t CheckZeroCrossing()
{
    uint32_t current_time = HAL_GetTick();
    static uint16_t previous_bemf = 0;
    uint16_t current_bemf = 0;
    uint8_t zero_cross = 0;
    
    // Select the floating phase based on current step
    switch(step)
    {
        case 1: // Phase C floating (AH_BL)
            current_bemf = bemfC;
            // Detect rising zero crossing (BEMF crosses neutral going up)
            if(previous_bemf < (neutral_voltage - zero_cross_threshold) && 
               current_bemf > (neutral_voltage + zero_cross_threshold))
            {
                zero_cross = 1;
            }
            break;
            
        case 2: // Phase B floating (AH_CL)
            current_bemf = bemfB;
            // Detect falling zero crossing
            if(previous_bemf > (neutral_voltage + zero_cross_threshold) && 
               current_bemf < (neutral_voltage - zero_cross_threshold))
            {
                zero_cross = 1;
            }
            break;
            
        case 3: // Phase A floating (BH_CL)
            current_bemf = bemfA;
            // Detect rising zero crossing
            if(previous_bemf < (neutral_voltage - zero_cross_threshold) && 
               current_bemf > (neutral_voltage + zero_cross_threshold))
            {
                zero_cross = 1;
            }
            break;
            
        case 4: // Phase C floating (BH_AL)
            current_bemf = bemfC;
            // Detect falling zero crossing
            if(previous_bemf > (neutral_voltage + zero_cross_threshold) && 
               current_bemf < (neutral_voltage - zero_cross_threshold))
            {
                zero_cross = 1;
            }
            break;
            
        case 5: // Phase B floating (CH_AL)
            current_bemf = bemfB;
            // Detect rising zero crossing
            if(previous_bemf < (neutral_voltage - zero_cross_threshold) && 
               current_bemf > (neutral_voltage + zero_cross_threshold))
            {
                zero_cross = 1;
            }
            break;
            
        case 6: // Phase A floating (CH_BL)
            current_bemf = bemfA;
            // Detect falling zero crossing
            if(previous_bemf > (neutral_voltage + zero_cross_threshold) && 
               current_bemf < (neutral_voltage - zero_cross_threshold))
            {
                zero_cross = 1;
            }
            break;
    }
    
    previous_bemf = current_bemf;
    
    if(zero_cross)
    {
        last_zero_cross_time = current_time;
        CalculateCommutationDelay();
    }
    
    return zero_cross;
}

void CalculateCommutationDelay()
{
    // Calculate 30-degree delay (electrical)
    // This is typically 1/6 of the time between zero crossings
    uint32_t time_since_last_commutation = HAL_GetTick() - lastcommutation_time;
    commutation_delay = time_since_last_commutation / 6;
    
    // Minimum and maximum delay limits
    if(commutation_delay < 1) commutation_delay = 1;
    if(commutation_delay > 50) commutation_delay = 50;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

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
  MX_TIM1_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */

  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

 	  pot = ADC_ReadPot(); // Read potentiometer
	  duty = map(pot, 0, 4095, 0, 999);

	  if(pot >= 100 && !startup_complete)
	  {
		  StartupSequence();
		  startup_complete = 1;
		  step = 1; // Start with step 1 after startup
	  }
	  else if(pot >= 100 && startup_complete)
	  {
		  // Read BEMF values
		  ReadBEMF();
		  
		  // Check for zero crossing and commutate if needed
		  if(CheckZeroCrossing() && zero_cross_detected == 0)
		  {
			  zero_cross_detected = 1;
		  }
		  
		  // Commutate after delay from zero crossing
		  if(zero_cross_detected && (HAL_GetTick() - last_zero_cross_time) >= commutation_delay)
		  {
			  step++;
			  if(step > 6) step = 1;
			  Commutation();
			  lastcommutation_time = HAL_GetTick();
			  zero_cross_detected = 0;
		  }
	  }
	  else
	  {
		  // Stop motor if pot is too low
		  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
		  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
		  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);
		  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, 0);
		  startup_complete = 0;
		  zero_cross_detected = 0;
	  }

	  HAL_Delay(1); // Small delay for ADC stability

  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitStructure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV2;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_7;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 83;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */
  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_Output_AL_Pin|GPIO_Output_BL_Pin|GPIO_Output_CL_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : GPIO_Output_AL_Pin GPIO_Output_BL_Pin GPIO_Output_CL_Pin */
  GPIO_InitStruct.Pin = GPIO_Output_AL_Pin|GPIO_Output_BL_Pin|GPIO_Output_CL_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PB7 PB8 PB9 */
  GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */


void Commutation()
{
	switch(step)
	{
		case 1:
			AH_BL();
			break;
		case 2:
			AH_CL();
			break;
		case 3:
			BH_CL();
			break;
		case 4:
			BH_AL();
			break;
		case 5:
			CH_AL();
			break;
		case 6:
			CH_BL();
			break;
		default:
			step = 1; // Reset to step 1 if invalid step
			AH_BL();
			break;
	}
}

void StartupSequence()
{
	step = 1;
	
	// Perform initial startup sequence with gradually decreasing delays
	for(int sequence = 0; sequence < 3; sequence++)
	{
		for(int i = 0; i < 6; i++)
		{
			switch(step)
			{
				case 1: AH_BL(); break;
				case 2: AH_CL(); break;
				case 3: BH_CL(); break;
				case 4: BH_AL(); break;
				case 5: CH_AL(); break;
				case 6: CH_BL(); break;
			}
			
			HAL_Delay(startup_step_time);
			step++;
			if(step > 6) step = 1;
		}
		// Gradually increase speed during startup
		startup_step_time = startup_step_time * 0.8;
		if(startup_step_time < 20) startup_step_time = 20;
	}
}


//	AH-->TIM1_CH1, AL-->GPIO_PC13
//	BH-->TIM1_CH2, BL-->GPIO_PC14
//	CH-->TIM1_CH3, CL-->GPIO_PC15

uint8_t AH_BL()	// Phase C Floating - Step 1
{
	// First disable all MOSFETs to avoid shoot-through
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, 0);
	
	HAL_Delay(1); // Dead time
	
	// Enable AH and BL
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, duty);		//	AH OPEN
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, 1);				//	BL OPEN

	return 1;
}

uint8_t AH_CL()	// Phase B Floating - Step 2
{
	// First disable all MOSFETs to avoid shoot-through
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, 0);
	
	HAL_Delay(1); // Dead time
	
	// Enable AH and CL
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, duty);		//	AH OPEN
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_15, 1);				//	CL OPEN

	return 1;
}

uint8_t BH_CL()	// Phase A Floating - Step 3
{
	// First disable all MOSFETs to avoid shoot-through
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, 0);
	
	HAL_Delay(1); // Dead time
	
	// Enable BH and CL
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, duty);		//	BH OPEN
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_15, 1);				//	CL OPEN

	return 1;
}

uint8_t BH_AL()	// Phase C Floating - Step 4
{
	// First disable all MOSFETs to avoid shoot-through
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, 0);
	
	HAL_Delay(1); // Dead time
	
	// Enable BH and AL
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, duty);		//	BH OPEN
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, 1);				//	AL OPEN

	return 1;
}

uint8_t CH_AL()	// Phase B Floating - Step 5
{
	// First disable all MOSFETs to avoid shoot-through
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, 0);
	
	HAL_Delay(1); // Dead time
	
	// Enable CH and AL
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, duty);		//	CH OPEN
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, 1);				//	AL OPEN

	return 1;
}

uint8_t CH_BL()	// Phase A Floating - Step 6
{
	// First disable all MOSFETs to avoid shoot-through
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15, 0);
	
	HAL_Delay(1); // Dead time
	
	// Enable CH and BL
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, duty);		//	CH OPEN
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, 1);				//	BL OPEN

	return 1;
}


uint16_t ADC_Read(uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    uint16_t adc_value = 0;
    
    // Configure the channel
    sConfig.Channel = channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_7CYCLES_5; // Slower sampling for better accuracy
    
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }
    
    // Start conversion
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 100);
    adc_value = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    
    return adc_value;
}

uint16_t ADC_ReadPot()
{
    // Read potentiometer from original channel
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 50);
    pot = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    
    return pot;
}

// Simple moving average filter for BEMF noise reduction
uint16_t FilterBEMF(uint16_t new_value, uint16_t *filter_buffer, uint8_t buffer_size)
{
    static uint8_t buffer_index = 0;
    uint32_t sum = 0;
    
    // Add new value to circular buffer
    filter_buffer[buffer_index] = new_value;
    buffer_index = (buffer_index + 1) % buffer_size;
    
    // Calculate average
    for(uint8_t i = 0; i < buffer_size; i++)
    {
        sum += filter_buffer[i];
    }
    
    return (uint16_t)(sum / buffer_size);
}


uint16_t map(uint16_t data, uint16_t In_min, uint16_t In_max, uint16_t Out_min, uint16_t Out_max)
{
	return Out_min + ((data - In_min) * (Out_max - Out_min)) / (In_max - In_min);
}




/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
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