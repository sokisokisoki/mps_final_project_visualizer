################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.c 

OBJS += \
./stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.o 

C_DEPS += \
./stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.d 


# Each subdirectory must supply rules for building sources it contributes
stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.o: /Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.c stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m7 -std=gnu11 -g3 -DARM_MATH_CM7 -DUSE_HAL_DRIVER -DSTM32F769xx -DUSE_STM32F769I_DISCO_REVB03 -c -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/adv7533" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/nt35510" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/otm8009a" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/STM32F769I-Discovery" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/Common" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Source/TransformFunctions" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/Device/ST/STM32F7xx/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/STM32F7xx_HAL_Driver/Inc" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/inc" -Og -ffunction-sections -Wall -Wdouble-promotion -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-stm32lib-2f-STM32F7xx_HAL_Driver-2f-Src-2f-Legacy

clean-stm32lib-2f-STM32F7xx_HAL_Driver-2f-Src-2f-Legacy:
	-$(RM) ./stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.cyclo ./stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.d ./stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.o ./stm32lib/STM32F7xx_HAL_Driver/Src/Legacy/stm32f7xx_hal_eth.su

.PHONY: clean-stm32lib-2f-STM32F7xx_HAL_Driver-2f-Src-2f-Legacy

