################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
S_SRCS += \
../startup/startup_stm32f769nihx.s 

OBJS += \
./startup/startup_stm32f769nihx.o 

S_DEPS += \
./startup/startup_stm32f769nihx.d 


# Each subdirectory must supply rules for building sources it contributes
startup/%.o: ../startup/%.s startup/subdir.mk
	arm-none-eabi-gcc -mcpu=cortex-m7 -g3 -c -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/inc" -x assembler-with-cpp -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@" "$<"

clean: clean-startup

clean-startup:
	-$(RM) ./startup/startup_stm32f769nihx.d ./startup/startup_stm32f769nihx.o

.PHONY: clean-startup

