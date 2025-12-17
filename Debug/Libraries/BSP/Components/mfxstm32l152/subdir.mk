################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Libraries/BSP/Components/mfxstm32l152/mfxstm32l152.c 

OBJS += \
./Libraries/BSP/Components/mfxstm32l152/mfxstm32l152.o 

C_DEPS += \
./Libraries/BSP/Components/mfxstm32l152/mfxstm32l152.d 


# Each subdirectory must supply rules for building sources it contributes
Libraries/BSP/Components/mfxstm32l152/%.o Libraries/BSP/Components/mfxstm32l152/%.su Libraries/BSP/Components/mfxstm32l152/%.cyclo: ../Libraries/BSP/Components/mfxstm32l152/%.c Libraries/BSP/Components/mfxstm32l152/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m7 -std=gnu11 -g3 -DARM_MATH_CM7 -DUSE_HAL_DRIVER -DSTM32F769xx -DUSE_STM32F769I_DISCO_REVB03 -c -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/adv7533" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/nt35510" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/otm8009a" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/STM32F769I-Discovery" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/Common" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Source/TransformFunctions" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/Device/ST/STM32F7xx/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/STM32F7xx_HAL_Driver/Inc" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/inc" -Og -ffunction-sections -Wall -Wdouble-promotion -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Libraries-2f-BSP-2f-Components-2f-mfxstm32l152

clean-Libraries-2f-BSP-2f-Components-2f-mfxstm32l152:
	-$(RM) ./Libraries/BSP/Components/mfxstm32l152/mfxstm32l152.cyclo ./Libraries/BSP/Components/mfxstm32l152/mfxstm32l152.d ./Libraries/BSP/Components/mfxstm32l152/mfxstm32l152.o ./Libraries/BSP/Components/mfxstm32l152/mfxstm32l152.su

.PHONY: clean-Libraries-2f-BSP-2f-Components-2f-mfxstm32l152

