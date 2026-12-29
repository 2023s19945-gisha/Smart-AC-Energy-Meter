#ifndef ENERGY_METER_I2CMASTER_H
#define ENERGY_METER_I2CMASTER_H
#include <stdint.h>
#define I2C_WRITE 0u
#define I2C_READ  1u
void i2c_init(void);
/* Address includes the R/W bit (7-bit address shifted left). Return 0 on success. */
uint8_t i2c_start(uint8_t address);
uint8_t i2c_write(uint8_t data);
void i2c_stop(void);
#endif
