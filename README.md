# STM32 Discovery Board - ADC with DMA and UART Example

This project demonstrates how to read a potentiometer value using ADC with DMA on an STM32 Discovery board and print the values to a serial port via UART.

## 🎯 Features

- **ADC Configuration**: 12-bit resolution, continuous conversion mode
- **DMA Transfer**: Automatic data transfer from ADC to memory without CPU intervention
- **UART Communication**: Serial output at 115200 baud rate
- **Real-time Display**: Shows ADC value, voltage, and percentage
- **Efficient Design**: Non-blocking operation using DMA interrupts

## 📋 Hardware Requirements

- STM32F4 Discovery Board (STM32F407VG)
- Potentiometer (10kΩ recommended)
- USB-to-Serial converter or built-in ST-Link UART
- Breadboard and jumper wires

## 🔌 Hardware Connections

### Potentiometer Wiring
```
Potentiometer Pin 1 (Left)  → GND
Potentiometer Pin 2 (Middle) → PA0 (ADC1_IN0)
Potentiometer Pin 3 (Right)  → 3.3V
```

### UART Connections (if using external USB-to-Serial)
```
STM32 PA2 (USART2_TX) → USB-Serial RX
STM32 PA3 (USART2_RX) → USB-Serial TX
STM32 GND             → USB-Serial GND
```

**Note**: Many STM32 Discovery boards have built-in ST-Link with virtual COM port functionality, so external USB-to-Serial may not be needed.

## 🛠️ Software Requirements

### Development Tools
- ARM GNU Toolchain (`arm-none-eabi-gcc`)
- STM32CubeF4 HAL Library
- ST-Link utilities or OpenOCD for flashing
- Serial terminal software (PuTTY, Tera Term, or Arduino Serial Monitor)

### Installation Steps

1. **Install ARM GNU Toolchain**
   ```bash
   # Ubuntu/Debian
   sudo apt-get install gcc-arm-none-eabi
   
   # macOS (using Homebrew)
   brew install arm-none-eabi-gcc
   
   # Windows: Download from ARM developer website
   ```

2. **Download STM32CubeF4**
   - Download from [STMicroelectronics website](https://www.st.com/en/embedded-software/stm32cubef4.html)
   - Extract to project directory or system location
   - Update `Makefile` paths if necessary

3. **Install ST-Link Tools**
   ```bash
   # Ubuntu/Debian
   sudo apt-get install stlink-tools
   
   # macOS
   brew install stlink
   ```

## 🏗️ Building the Project

1. **Clone or Download Project**
   ```bash
   git clone <repository-url>
   cd stm32-adc-dma-uart
   ```

2. **Update Makefile Paths**
   Edit `Makefile` and update the HAL library paths:
   ```makefile
   HAL_DIR = /path/to/STM32Cube_FW_F4_V1.27.1/Drivers/STM32F4xx_HAL_Driver
   CMSIS_DIR = /path/to/STM32Cube_FW_F4_V1.27.1/Drivers/CMSIS
   ```

3. **Add Required Files**
   Ensure you have these additional files (from STM32CubeF4):
   - `startup/startup_stm32f407xx.s`
   - `STM32F407VGTx_FLASH.ld` (linker script)

4. **Build the Project**
   ```bash
   make clean
   make all
   ```

## 📡 Flashing and Running

1. **Connect STM32 Discovery Board**
   - Connect via USB (ST-Link)
   - Ensure board is powered

2. **Flash the Program**
   ```bash
   # Using st-flash
   make flash
   
   # Or using OpenOCD
   make flash-openocd
   ```

3. **Open Serial Terminal**
   - Baud rate: 115200
   - Data bits: 8
   - Stop bits: 1
   - Parity: None
   - Flow control: None

4. **View Output**
   You should see output like:
   ```
   STM32 ADC with DMA - Potentiometer Reader
   Format: ADC_Value | Voltage (V) | Percentage
   ----------------------------------------
   ADC: 2048 | Voltage: 1.649V | Percentage: 50.0%
   ADC: 1024 | Voltage: 0.825V | Percentage: 25.0%
   ADC: 3072 | Voltage: 2.474V | Percentage: 75.0%
   ```

## ⚙️ Configuration Details

### ADC Configuration
- **Resolution**: 12-bit (0-4095)
- **Reference Voltage**: 3.3V
- **Sampling Time**: 3 cycles
- **Conversion Mode**: Continuous
- **DMA Mode**: Circular

### DMA Configuration
- **Direction**: Peripheral to Memory
- **Data Width**: 32-bit (word aligned)
- **Mode**: Circular (continuous operation)
- **Priority**: Low

### UART Configuration
- **Baud Rate**: 115200
- **Word Length**: 8 bits
- **Stop Bits**: 1
- **Parity**: None
- **Hardware Flow Control**: None

## 🔧 Customization

### Changing Update Rate
Modify the delay in `main.c`:
```c
HAL_Delay(500);  // Change to desired delay in milliseconds
```

### Different ADC Channel
1. Change the GPIO pin configuration in `MX_GPIO_Init()`
2. Update the ADC channel in `MX_ADC1_Init()`:
   ```c
   sConfig.Channel = ADC_CHANNEL_X;  // Replace X with desired channel
   ```

### Different UART Settings
Modify `MX_USART2_UART_Init()` function:
```c
huart2.Init.BaudRate = 9600;  // Change baud rate
```

## 🐛 Troubleshooting

### Common Issues

1. **No Serial Output**
   - Check UART connections
   - Verify baud rate settings
   - Ensure correct COM port selection

2. **Compilation Errors**
   - Verify ARM toolchain installation
   - Check HAL library paths in Makefile
   - Ensure all required files are present

3. **Flash Errors**
   - Check ST-Link connection
   - Try different USB port/cable
   - Ensure board is powered

4. **Unstable ADC Readings**
   - Check potentiometer connections
   - Add decoupling capacitor (100nF) near ADC pin
   - Ensure proper grounding

### Debugging

1. **Using GDB**
   ```bash
   make debug
   ```

2. **Check DMA Operation**
   - Monitor `adc_value` variable
   - Verify DMA interrupt is firing
   - Check HAL_ADC_ConvCpltCallback()

## 📚 Code Structure

```
├── main.c                    # Main application code
├── main.h                    # Main header file
├── stm32f4xx_it.c           # Interrupt service routines
├── stm32f4xx_it.h           # Interrupt headers
├── stm32f4xx_hal_msp.c      # MSP initialization
├── stm32f4xx_hal_conf.h     # HAL configuration
├── system_stm32f4xx.c       # System initialization
├── Makefile                 # Build configuration
└── README.md                # This file
```

## 🎓 Learning Objectives

This example demonstrates:
- ADC peripheral configuration and usage
- DMA setup for efficient data transfer
- UART communication for debugging/output
- Interrupt handling and callbacks
- Real-time embedded system programming
- STM32 HAL library usage

## 📖 Further Reading

- [STM32F4 Reference Manual](https://www.st.com/resource/en/reference_manual/dm00031020-stm32f405-415-stm32f407-417-stm32f427-437-and-stm32f429-439-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf)
- [STM32CubeF4 HAL Documentation](https://www.st.com/resource/en/user_manual/dm00105879-description-of-stm32f4-hal-and-ll-drivers-stmicroelectronics.pdf)
- [ADC with DMA Tutorial](https://embeddedthere.com/stm32-adc-tutorial-using-dma-with-hal-code-example/)

## 📝 License

This project is provided as-is for educational purposes. Feel free to modify and use according to your needs.

## 🤝 Contributing

Feel free to submit issues, fork the repository, and create pull requests for any improvements.