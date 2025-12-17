################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery.c \
../Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_audio.c \
../Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_eeprom.c \
../Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_lcd.c \
../Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_sdram.c 

OBJS += \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery.o \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_audio.o \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_eeprom.o \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_lcd.o \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_sdram.o 

C_DEPS += \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery.d \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_audio.d \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_eeprom.d \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_lcd.d \
./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_sdram.d 


# Each subdirectory must supply rules for building sources it contributes
Libraries/BSP/STM32F769I-Discovery/%.o Libraries/BSP/STM32F769I-Discovery/%.su Libraries/BSP/STM32F769I-Discovery/%.cyclo: ../Libraries/BSP/STM32F769I-Discovery/%.c Libraries/BSP/STM32F769I-Discovery/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m7 -std=gnu11 -g3 -DARM_MATH_CM7 -DUSE_HAL_DRIVER -DSTM32F769xx -DUSE_STM32F769I_DISCO_REVB03 -c -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/adv7533" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/nt35510" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/otm8009a" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/STM32F769I-Discovery" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/Common" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Source/TransformFunctions" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/Device/ST/STM32F7xx/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/STM32F7xx_HAL_Driver/Inc" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/inc" -Og -ffunction-sections -Wall -Wdouble-promotion -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Libraries-2f-BSP-2f-STM32F769I-2d-Discovery

clean-Libraries-2f-BSP-2f-STM32F769I-2d-Discovery:
	-$(RM) ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery.cyclo ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery.d ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery.o ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery.su ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_audio.cyclo ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_audio.d ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_audio.o ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_audio.su ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_eeprom.cyclo ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_eeprom.d ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_eeprom.o ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_eeprom.su ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_lcd.cyclo ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_lcd.d ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_lcd.o ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_lcd.su ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_sdram.cyclo ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_sdram.d ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_sdram.o ./Libraries/BSP/STM32F769I-Discovery/stm32f769i_discovery_sdram.su

.PHONY: clean-Libraries-2f-BSP-2f-STM32F769I-2d-Discovery

