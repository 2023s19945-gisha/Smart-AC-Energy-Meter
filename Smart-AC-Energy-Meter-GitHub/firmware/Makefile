# Build helper added for repository reproducibility.
# Exact historical I2C library was not supplied; util/twimaster.c is a new compatible helper.
MCU ?= atmega328p
F_CPU ?= 16000000UL
TARGET := energy_meter_final
CC := avr-gcc
OBJCOPY := avr-objcopy
SIZE := avr-size
AVRDUDE ?= avrdude
PROGRAMMER ?= usbasp
PORT ?= usb
ISP_SPEED ?= 3
SRC := energy_meter_final.c util/twimaster.c
OBJ := $(SRC:.c=.o)
CFLAGS := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=gnu99 -Os -Wall -Wextra -I. -MMD -MP
LDFLAGS := -mmcu=$(MCU) -Wl,-Map=$(TARGET).map,--gc-sections
.PHONY: all program clean size
all: $(TARGET).hex size
$(TARGET).elf: $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) -lm
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom -R .fuse -R .lock $< $@
size: $(TARGET).elf
	$(SIZE) --mcu=$(MCU) --format=avr $<
# Programming only with mains physically disconnected and a safe low-voltage supply.
# Does not write fuse bytes or EEPROM explicitly; chip erase can erase EEPROM depending on EESAVE.
program: $(TARGET).hex
	$(AVRDUDE) -p $(MCU) -c $(PROGRAMMER) -P $(PORT) -B $(ISP_SPEED) -U flash:w:$<:i
clean:
	rm -f $(OBJ) $(OBJ:.o=.d) $(TARGET).elf $(TARGET).hex $(TARGET).map
-include $(OBJ:.o=.d)
