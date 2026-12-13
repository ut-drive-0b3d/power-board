######################################

TARGET = _drive
# debug build?
DEBUG = 1
# optimization
OPT = -Og
# Build path
BUILD_DIR = .build/app
OBJ_DIR = $(BUILD_DIR)/obj
MAKEFILE_NAME = Makefile_app.mk
  
######################################
######################################
######################################

C_SOURCES =  \
	_app/main.c \
	_app/system.c \
	src/HOST_COMM/HOST_COMM.c \
	src/system_stm32f4xx.c \
	src/stm32f4xx_it.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/misc.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_gpio.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_rcc.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_exti.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_tim.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_rtc.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_usart.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_dma.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_dbgmcu.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_spi.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_adc.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_flash.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_iwdg.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_pwr.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_crc.c \
	src/eeprom/eeprom.c \
	src/task.c \
	src/condiv_data/condiv_data.c \
	src/rtc_register/rtc_register.c \
	src/utils/utils.c \
	src/utils/utils_usart.c \
	src/SYSTEM_STRUCTS/SYSTEM_STRUCTS.c \
	src/SYSTEM_STRUCTS/_SYSTEM_STRUCTS_conf.c \
	src/SYSTEM_STRUCTS/Stats.c \
	src/SYSTEM_STRUCTS/SYSTEM_DATA.c \
	src/SYSTEM_STRUCTS/HW.c \
	src/SYSTEM_STRUCTS/EEvar.c \
	src/time_manager/rtc_clock.c \
	src/time_manager/time_manager.c \
	src/main_comm/MAIN_COMM.c \
	src/main_comm/user/MAIN_COMM_Mag.c \
	src/main_comm/MAIN_COMM_Config.c \
	src/main_comm/MAIN_COMM_Helper.c \
	src/main_comm/MAIN_COMM_UART_Setup.c \
	src/main_comm/MAIN_COMM_User_Master.c \
	src/main_comm/MAIN_COMM_Var.c \
	src/main_comm/MAIN_COMM_VarLegacy.c \
	src/checksum/Checksum16.c \
	src/checksum/Checksum32.c \
	src/hw/analog_input/analog_input.c \
	src/hw/analog_input/analog_input_user.c \
	src/hw/dig_in/dig_in.c \
	src/hw/dig_in/dig_in_conf.c \
	src/hw/dig_out/dig_out.c \
	src/hw/dig_out/dig_out_conf.c \
	src/hw/pwm_out/pwm_out.c \
	src/hw/pwm_out/pwm_out_TIM1.c \
	src/hw/pwm_out/pwm_out_TIM2.c \
	src/hw/pwm_out/pwm_out_TIM3.c \
	src/hw/spi/spi_mux.c \
	src/hw/spi/spi_mux_low.c \
	src/system/batt_perc.c \
	src/system/supply_manager.c \
	src/system/supply_manager_mean_v.c \
	src/system/leds.c \
	src/system/laser.c \
	src/system/wdg.c \
	src/HOST_COMM/HOST_COMM_UART.c \
	src/motors/motors.c \
	src/motors/motors_conf.c \
	src/motors/motors__MC33931.c \
	src/motors/motors__BTN7970_SINGLE.c \
	src/motors/hub_motor.c \
	src/motors/drive_motors.c \
	src/system/tags.c \
	src/system/appl.c \
	src/system/appl_drive.c \
	src/system/appl_hub.c \
	src/system/appl_pos.c \
	src/system/appl_drive_target_duty.c \
	src/system/appl_drive_run.c \
	src/system/appl_drive_manual.c \
	src/system/appl_drive_button.c \
	src/system/buzzer.c \
	src/system/ext_buzzer.c \
	src/pid_regulators/pid_regulators.c \

C_INCLUDES =  \
  -IDrivers/CMSIS/ST/STM32F4xx/Include/ \
	-IDrivers/CMSIS/Include/ \
	-IDrivers/STM32F4xx_StdPeriph_Driver/inc/ \
	-I_app/ \
	-Isrc/ \
	-Isrc/eeprom \
	-Isrc/condiv_data \
	-Isrc/rtc_register \
	-Isrc/HOST_COMM \
	-Isrc/utils \
	-Isrc/SYSTEM_STRUCTS \
	-Isrc/time_manager \
	-Isrc/system \
	-Isrc/pid_regulators \
	-Isrc/motors \
	-Isrc/main_comm \
	-Isrc/main_comm/user \
	-Isrc/main_comm/types \
	-Isrc/checksum \
	-Isrc/hw \
	-Isrc/hw/analog_input \
	-Isrc/hw/dig_out \
	-Isrc/hw/dig_in \
	-Isrc/hw/pwm_out \
	-Isrc/hw/spi \

ASM_SOURCES =  \
	./startup_stm32f407xx.s

#######################################
# binaries
#######################################
CC = arm-none-eabi-gcc
AS = arm-none-eabi-gcc -x assembler-with-cpp
CP = arm-none-eabi-objcopy
SZ = arm-none-eabi-size

#######################################
# CFLAGS
#######################################

# per vedere tutte le define auto-definite usare:
# ./arm-none-eabi-gcc -dM -E - </dev/null

# cpu
CPU = -mcpu=cortex-m4

# fpu
FPU = -mfpu=fpv4-sp-d16

# float-abi
FLOAT-ABI = -mfloat-abi=hard

# mcu
#MCU = $(CPU) 
#MCU = $(CPU) -mthumb
MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

# macros for gcc
# AS defines
AS_DEFS = 

# C defines
C_DEFS =  \
	-DUSE_STDPERIPH_DRIVER \
	-DSTM32F4XX \
	-DMANGUSTA_DISCOVERY \
	-DHSE_VALUE=8000000 \

# AS includes
AS_INCLUDES = 

# compile gcc flags
ASFLAGS = $(MCU) $(AS_DEFS) $(AS_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections

CFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) \
	-Wall \
	-std=c11 \
	-Wno-unused-function \
	-Wno-switch \
	-fdata-sections \
	-ffunction-sections \

ifeq ($(DEBUG), 1)
	CFLAGS += -g -gdwarf-2
endif

# Generate dependency information
CFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"
CFLAGS += -O1

#######################################
# LDFLAGS
#######################################
# link script
LDSCRIPT = STM32F407VGTX_app.ld

# libraries
LIBS = -lc -lm -lnosys 
LIBDIR = 
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBDIR) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

#######################################
# build the application
#######################################
# list of objects
OBJECTS = $(addprefix $(OBJ_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
# list of ASM program objects
OBJECTS += $(addprefix $(OBJ_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

# nota: il @ sopprime l'echo del comando
$(OBJ_DIR)/%.o: %.c $(MAKEFILE_NAME)   
	@echo $<
	@$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(OBJ_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

# nota: il @ sopprime l'echo del comando
$(OBJ_DIR)/%.o: %.s $(MAKEFILE_NAME) 
	@echo $<
	@$(AS) -c $(CFLAGS) $< -o $@

# target all
# nota: il @ sopprime l'echo del comando
all: $(OBJECTS) $(MAKEFILE_NAME) 	
	@$(CC) $(OBJECTS) $(LDFLAGS) -o $(BUILD_DIR)/$(TARGET).elf
	@$(SZ) $(BUILD_DIR)/$(TARGET).elf
	$(CP) -O ihex $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex	

# $(CP) -O binary -S $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin --> binary file, soppresso perche' tiene piu' di 400MB e non so a cosa serve

# target clean
clean:
	-del /f /q "$(subst /,\,$(OBJ_DIR))\*.o" "$(subst /,\,$(OBJ_DIR))\*.d" "$(subst /,\,$(OBJ_DIR))\*.lst"

#######################################
# dependencies
#######################################
-include $(wildcard $(OBJECTS:.o=.d))

# *** EOF ***
