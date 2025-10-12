# Zero-Crossing Detection Configuration Guide

## Hardware Setup Required

### ADC Channel Configuration:
- **ADC_IN4 (PA4)**: Phase A BEMF sensing
- **ADC_IN5 (PA5)**: Phase B BEMF sensing  
- **ADC_IN6 (PA6)**: Phase C BEMF sensing
- **ADC_IN7 (PA7)**: Potentiometer (existing)

### Hardware Circuit for Each Phase:

```
Motor Phase X ----[R1 33kΩ]----+----[R2 10kΩ]---- MCU ADC Pin
                               |
                             [C 100nF]
                               |
                              GND

Voltage Divider: (Phase_Voltage * 10kΩ) / (33kΩ + 10kΩ) = ADC_Input
```

### Virtual Neutral Point:
```
+3.3V ----[R 10kΩ]----+----[R 10kΩ]---- Virtual Neutral (1.65V)
                      |
                     GND
                     
ADC Value for 1.65V = (1.65V / 3.3V) * 4095 = 2048
```

## STM32CubeMX Configuration

### 1. ADC Configuration:
- **Mode**: Single Conversion
- **Resolution**: 12-bit
- **Sampling Time**: 7.5 cycles (for better accuracy)
- **Channels**: Configure ADC_IN4, ADC_IN5, ADC_IN6, ADC_IN7

### 2. GPIO Configuration:
- **PA4**: Analog mode (ADC_IN4)
- **PA5**: Analog mode (ADC_IN5)
- **PA6**: Analog mode (ADC_IN6)
- **PA7**: Analog mode (ADC_IN7)

### 3. Remove EXTI Configuration:
- **PB7, PB8, PB9**: Change from EXTI to regular GPIO or analog input
- Remove EXTI interrupt handlers

## Software Parameters to Tune

### 1. Zero-Cross Threshold:
```c
uint16_t zero_cross_threshold = 50; // Adjust based on noise level
```

### 2. Neutral Voltage:
```c
uint16_t neutral_voltage = 2048; // Should be Vcc/2 in ADC counts
```

### 3. Commutation Delay:
```c
// Typically 30° electrical = 1/12 of electrical cycle
// Or 1/6 of time between zero crossings
```

## Calibration Process

### 1. Measure Neutral Point:
```c
// With motor stopped, read all three phases
// Average should be close to 2048 (for 3.3V system)
uint16_t neutral_calibration = (bemfA + bemfB + bemfC) / 3;
```

### 2. Adjust Threshold:
- Start with threshold = 50
- Increase if too sensitive to noise
- Decrease if missing zero crossings

### 3. Timing Calibration:
- Monitor commutation frequency
- Adjust commutation_delay for smooth operation
- Should be 30° after zero crossing

## Alternative: Comparator-Based Detection

For better performance, use built-in comparators:

```c
// Use STM32 comparator peripheral
// Connect BEMF to COMP+ input
// Connect virtual neutral to COMP- input
// Interrupt on comparator output change
```

## Troubleshooting

### Problem: No Zero Crossings Detected
- Check hardware connections
- Verify ADC readings are changing
- Reduce threshold value
- Check neutral voltage calibration

### Problem: False Zero Crossings
- Increase threshold value
- Add more filtering
- Check for electrical noise
- Improve PCB layout

### Problem: Motor Doesn't Start Smoothly
- Increase startup sequence duration
- Adjust commutation delay
- Check phase connections
- Verify PWM signals

## Performance Tips

1. **Use DMA**: Configure ADC with DMA for faster readings
2. **Interrupt-Based**: Use ADC conversion complete interrupt
3. **Filtering**: Implement digital filters for noise reduction
4. **Timing**: Use hardware timers for precise commutation timing