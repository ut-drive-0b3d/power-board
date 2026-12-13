######################################

TARGET = _drive_boot
# debug build?
DEBUG = 1
# optimization
OPT = -Og
# Build path
BUILD_DIR = .build/boot
OBJ_DIR = $(BUILD_DIR)/obj
MAKEFILE_NAME = Makefile_boot.mk

######################################
######################################
######################################

C_SOURCES =  \
	_boot/main.c \
	_boot/system.c \
	src/flash/flash.c \
	src/timer/timer.c \
	src/HOST_COMM/HOST_COMM.c \
	src/system_stm32f4xx.c \
	src/stm32f4xx_it.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/misc.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_gpio.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_rcc.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_exti.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_usart.c \
	Drivers/STM32F4xx_StdPeriph_Driver/src/stm32f4xx_flash.c \
	src/condiv_data/condiv_data.c \
	src/utils/utils.c \
	src/SYSTEM_STRUCTS/SYSTEM_STRUCTS.c \
	src/SYSTEM_STRUCTS/_SYSTEM_STRUCTS_conf.c \
	src/SYSTEM_STRUCTS/HW.c \
	src/checksum/Checksum16.c \
	src/hw/dig_in/dig_in.c \
	src/hw/dig_in/dig_in_conf.c \
	src/hw/dig_out/dig_out.c \
	src/hw/dig_out/dig_out_conf.c \
	src/HOST_COMM/HOST_COMM_UART.c \

C_INCLUDES =  \
  -IDrivers/CMSIS/ST/STM32F4xx/Include/ \
	-IDrivers/CMSIS/Include/ \
	-IDrivers/STM32F4xx_StdPeriph_Driver/inc/ \
	-I_boot/ \
	-Isrc/ \
	-Isrc/timer \
	-Isrc/flash \
	-Isrc/condiv_data \
	-Isrc/HOST_COMM \
	-Isrc/utils \
	-Isrc/SYSTEM_STRUCTS \
	-Isrc/checksum \
	-Isrc/hw \
	-Isrc/hw/dig_out \
	-Isrc/hw/dig_in \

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
LDSCRIPT = STM32F407VGTX_boot.ld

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
