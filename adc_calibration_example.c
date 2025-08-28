/* ADC Kalibrasyon ve Gelişmiş Konfigürasyon Örneği */

// main.h dosyasına eklenecek include (eğer yoksa)
// #include "stm32f4xx_hal_adc_ex.h"

/* ADC1 Init fonksiyonuna eklenecek kalibasyon kodu */
static void MX_ADC1_Init_With_Calibration(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    /* ADC konfigürasyonu */
    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    
    if (HAL_ADC_Init(&hadc1) != HAL_OK)
    {
        Error_Handler();
    }

    /* ADC Kalibrasyonu (STM32F4'te varsa) */
    // Not: STM32F4'te bu fonksiyon olmayabilir, STM32L4/H7'de var
    // HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);

    /* Kanal konfigürasyonu */
    sConfig.Channel = ADC_CHANNEL_0;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES; // En uzun sampling time
    
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }
}

/* Gelişmiş ADC okuma fonksiyonu */
uint16_t Read_ADC_Advanced(void)
{
    uint32_t adc_sum = 0;
    const uint8_t samples = 16; // 16 örnek al ve ortalamasını hesapla
    
    for(uint8_t i = 0; i < samples; i++)
    {
        HAL_ADC_Start(&hadc1);
        
        if(HAL_ADC_PollForConversion(&hadc1, 1000) == HAL_OK)
        {
            adc_sum += HAL_ADC_GetValue(&hadc1);
        }
        
        HAL_ADC_Stop(&hadc1);
        HAL_Delay(1); // Kısa bekleme
    }
    
    return (uint16_t)(adc_sum / samples);
}

/* VREF kontrolü için internal reference okuma (STM32F4'te channel 17) */
float Get_VREF_Voltage(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    uint16_t vrefint_data;
    float vref_voltage;
    
    // Internal reference channel konfigürasyonu
    sConfig.Channel = ADC_CHANNEL_VREFINT; // Channel 17
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
    
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
    
    HAL_ADC_Start(&hadc1);
    if(HAL_ADC_PollForConversion(&hadc1, 1000) == HAL_OK)
    {
        vrefint_data = HAL_ADC_GetValue(&hadc1);
    }
    HAL_ADC_Stop(&hadc1);
    
    // VREFINT tipik olarak 1.21V (datasheet'te belirtilen değer)
    // VREF = 1.21V * 4095 / vrefint_data
    vref_voltage = (1.21f * 4095.0f) / vrefint_data;
    
    // Kanalı tekrar PA0'a ayarla
    sConfig.Channel = ADC_CHANNEL_0;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
    
    return vref_voltage;
}

/* Kullanım örneği main loop'ta */
/*
void main_loop_example(void)
{
    float actual_vref = Get_VREF_Voltage();
    uint16_t adc_value = Read_ADC_Advanced();
    float actual_voltage = (adc_value * actual_vref) / 4095.0f;
    
    sprintf(uart_buffer, "ADC: %d, VREF: %.3fV, Voltage: %.3fV\r\n", 
            adc_value, actual_vref, actual_voltage);
    HAL_UART_Transmit(&huart2, (uint8_t*)uart_buffer, strlen(uart_buffer), 1000);
}
*/