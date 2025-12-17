################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/audio_analyzer.c \
../src/audio_capture.c \
../src/colors.c \
../src/display_driver.c \
../src/init.c \
../src/main.c \
../src/praticle_system.c \
../src/simulated_audio.c \
../src/uart.c \
../src/visualizer.c 

OBJS += \
./src/audio_analyzer.o \
./src/audio_capture.o \
./src/colors.o \
./src/display_driver.o \
./src/init.o \
./src/main.o \
./src/praticle_system.o \
./src/simulated_audio.o \
./src/uart.o \
./src/visualizer.o 

C_DEPS += \
./src/audio_analyzer.d \
./src/audio_capture.d \
./src/colors.d \
./src/display_driver.d \
./src/init.d \
./src/main.d \
./src/praticle_system.d \
./src/simulated_audio.d \
./src/uart.d \
./src/visualizer.d 


# Each subdirectory must supply rules for building sources it contributes
src/%.o src/%.su src/%.cyclo: ../src/%.c src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m7 -std=gnu11 -g3 -DARM_MATH_CM7 -DUSE_HAL_DRIVER -DSTM32F769xx -DUSE_STM32F769I_DISCO_REVB03 -c -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/adv7533" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/nt35510" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/otm8009a" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/STM32F769I-Discovery" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/Libraries/BSP/Components/Common" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Source/TransformFunctions" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/Device/ST/STM32F7xx/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/CMSIS/DSP/Include" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/stm32lib/STM32F7xx_HAL_Driver/Inc" -I"/Users/pjs/STM32CubeIDE/workspace_1.19.0/FinalTemplate/inc" -Og -ffunction-sections -Wall -Wdouble-promotion -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-src

clean-src:
	-$(RM) ./src/audio_analyzer.cyclo ./src/audio_analyzer.d ./src/audio_analyzer.o ./src/audio_analyzer.su ./src/audio_capture.cyclo ./src/audio_capture.d ./src/audio_capture.o ./src/audio_capture.su ./src/colors.cyclo ./src/colors.d ./src/colors.o ./src/colors.su ./src/display_driver.cyclo ./src/display_driver.d ./src/display_driver.o ./src/display_driver.su ./src/init.cyclo ./src/init.d ./src/init.o ./src/init.su ./src/main.cyclo ./src/main.d ./src/main.o ./src/main.su ./src/praticle_system.cyclo ./src/praticle_system.d ./src/praticle_system.o ./src/praticle_system.su ./src/simulated_audio.cyclo ./src/simulated_audio.d ./src/simulated_audio.o ./src/simulated_audio.su ./src/uart.cyclo ./src/uart.d ./src/uart.o ./src/uart.su ./src/visualizer.cyclo ./src/visualizer.d ./src/visualizer.o ./src/visualizer.su

.PHONY: clean-src

