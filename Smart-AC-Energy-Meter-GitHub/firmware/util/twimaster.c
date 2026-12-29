/*
 * New repository helper, written for the small I2C API used by energy_meter_final.c.
 * Not the original historical library; target-board behavior is unverified.
 * Hardware TWI at 100 kHz, external SDA/SCL pull-ups required.
 */
#include <avr/io.h>
#include <util/twi.h>
#include "i2cmaster.h"
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#define TWI_HZ 100000UL
#define TWI_WAIT_LIMIT 60000u
#if F_CPU < (16UL * TWI_HZ)
#error F_CPU too low for the configured TWI bit rate
#endif
static uint8_t wait_interrupt(void)
{
    uint16_t loops = TWI_WAIT_LIMIT;
    while (!(TWCR & (1 << TWINT))) {
        if (--loops == 0) {
            TWCR = 0;
            TWCR = (1 << TWEN);
            return 1;
        }
    }
    return 0;
}
void i2c_init(void)
{
    TWSR &= (uint8_t)~((1 << TWPS0) | (1 << TWPS1));
    TWBR = (uint8_t)((F_CPU / TWI_HZ - 16UL) / 2UL);
    TWCR = (1 << TWEN);
}
uint8_t i2c_start(uint8_t address)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    if (wait_interrupt() || (TW_STATUS != TW_START && TW_STATUS != TW_REP_START))
        return 1;
    TWDR = address;
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (wait_interrupt()) return 1;
    return TW_STATUS != ((address & 1u) ? TW_MR_SLA_ACK : TW_MT_SLA_ACK);
}
uint8_t i2c_write(uint8_t data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    if (wait_interrupt()) return 1;
    return TW_STATUS != TW_MT_DATA_ACK;
}
void i2c_stop(void)
{
    uint16_t loops = TWI_WAIT_LIMIT;
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
    while (TWCR & (1 << TWSTO)) {
        if (--loops == 0) {
            TWCR = 0;
            TWCR = (1 << TWEN);
            break;
        }
    }
}
