#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include "util/i2cmaster.h"

/* ================================================================
   AC ENERGY METER - ATmega328P
   Final hardware: 2 push buttons + 1 LED

   ZMPT101B OUT -> ADC0 / PC0 / pin 23
   SCT-013     -> ADC1 / PC1 / pin 24
   LCD SDA     -> PC4 / pin 27
   LCD SCL     -> PC5 / pin 28
   MENU        -> PD2 / pin 4, active LOW
   ENERGY RESET-> PD5 / pin 11, active LOW
   STATUS LED  -> PD6 / pin 12, active LOW

   Features:
   - RMS voltage/current measurement
   - Energy accumulation
   - Energy EEPROM restore
   - Maximum current and power
   - Cost estimate
   - Energy-limit slow LED blink
   - Overload fast LED blink
   - Voltage alarm
   - 2-second long-press energy reset
   - Timer0 compare interrupt for milliseconds

   IMPORTANT:
   The power calculation below is Vrms * Irms. This is apparent
   power (VA) and is close to real watts for resistive loads such
   as bulbs/heaters. It is NOT true real power for low-power-factor
   motors/fans. A true-W/PF version needs synchronized voltage and
   current waveform sampling and separate phase calibration.
   ================================================================ */

/* ---------------- LCD ---------------- */
#define LCD_ADDR       0x27
#define BACKLIGHT      0x08
#define EN              0x04
#define RS              0x01

/* ---------------- ADC ---------------- */
#define VOLT_ADC_CHANNEL  0       /* ZMPT101B OUT -> ADC0 / pin 23 */
#define CURR_ADC_CHANNEL  1       /* SCT-013      -> ADC1 / pin 24 */

/* ---------------- Calibration ----------------
   Use the measured hardware values from your final PCB.
   Recalibrate VOLTAGE_CAL and CURRENT_CAL with a trusted meter.
*/
#define VOLTAGE_CAL       2.870f
#define CURRENT_CAL       1.000f
#define CT_TURNS          3.0f
#define CT_RATIO          2000.0f
#define BURDEN_OHMS       214.0f
#define ADC_VREF          5.15f
#define ADC_COUNTS        1023.0f

/* Keep the noise cutoff from the tested final version. */
#define CURRENT_NOISE_P2P_CUTOFF  25
#define VOLTAGE_NOISE_P2P_CUTOFF  30

#define NUM_SAMPLES       1000

/* ---------------- User features ----------------
   Change these limits to suit your project.
*/
#define ENERGY_LIMIT_WH   100.0f   /* 100 Wh = 0.1 kWh; use 1000 for 1 kWh */
#define POWER_LIMIT_W     1000.0f
#define CURRENT_LIMIT_A   5.0f
#define VOLTAGE_LOW_V     200.0f
#define VOLTAGE_HIGH_V    250.0f

/* Simple flat-rate cost estimate. Change to your tariff. */
#define COST_PER_KWH      60.0f

/* EEPROM: save approximately every 15 minutes when energy changed. */
#define EEPROM_SAVE_MS    900000UL
#define EEPROM_MAGIC      0x4D45U

/* ---------------- Buttons ---------------- */
#define BTN_MENU          PD2       /* pin 4 */
#define BTN_RESET         PD5       /* pin 11 */

/* ---------------- One LED, active LOW ---------------- */
#define LED_STATUS        PD6       /* pin 12 */

/* ---------------- Timer ---------------- */
volatile uint32_t g_ms = 0;

ISR(TIMER0_COMPA_vect)
{
    g_ms++;
}

static uint32_t millis_get(void)
{
    uint32_t v;

    cli();
    v = g_ms;
    sei();

    return v;
}

static void timer0_init(void)
{
    /* 16 MHz / 64 / 250 = 1000 Hz -> 1 ms interrupt */
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00);
    OCR0A  = 249;
    TIMSK0 = (1 << OCIE0A);
}

/* ================================================================
   LCD FUNCTIONS
   ================================================================ */
static void i2c_lcd_write4(uint8_t nibble, uint8_t rs)
{
    uint8_t data = (nibble & 0xF0) | BACKLIGHT | (rs ? RS : 0);

    i2c_start((LCD_ADDR << 1) | I2C_WRITE);
    i2c_write(data | EN);
    i2c_stop();
    _delay_us(2);

    i2c_start((LCD_ADDR << 1) | I2C_WRITE);
    i2c_write(data & (uint8_t)~EN);
    i2c_stop();
    _delay_us(80);
}

static void lcd_send(uint8_t value, uint8_t rs)
{
    i2c_lcd_write4(value & 0xF0, rs);
    i2c_lcd_write4((value << 4) & 0xF0, rs);
}

static void lcd_cmd(uint8_t cmd)
{
    lcd_send(cmd, 0);

    if (cmd == 0x01 || cmd == 0x02)
        _delay_ms(2);
}

static void lcd_data(uint8_t d)
{
    lcd_send(d, 1);
}

static void lcd_init(void)
{
    _delay_ms(100);

    i2c_lcd_write4(0x30, 0);
    _delay_ms(5);

    i2c_lcd_write4(0x30, 0);
    _delay_us(200);

    i2c_lcd_write4(0x30, 0);
    _delay_us(200);

    i2c_lcd_write4(0x20, 0);
    _delay_us(200);

    lcd_cmd(0x28);   /* 4-bit, 2-line, 5x8 */
    lcd_cmd(0x0C);   /* display ON, cursor OFF */
    lcd_cmd(0x06);   /* entry mode */
    lcd_cmd(0x01);   /* clear */
    _delay_ms(2);
}

static void lcd_gotoxy(uint8_t col, uint8_t row)
{
    uint8_t row_offsets[] = {0x00, 0x40};

    if (row > 1)
        row = 1;

    lcd_cmd(0x80 | (col + row_offsets[row]));
}

static void lcd_print_line(uint8_t row, const char *s)
{
    uint8_t i = 0;

    lcd_gotoxy(0, row);

    while (*s && i < 16)
    {
        lcd_data(*s++);
        i++;
    }

    while (i < 16)
    {
        lcd_data(' ');
        i++;
    }
}

/* ================================================================
   ADC
   ================================================================ */
static void adc_init(void)
{
    /* AVCC as ADC reference; AREF has external 100 nF to GND. */
    ADMUX = (1 << REFS0);

    ADCSRA = (1 << ADEN) |
             (1 << ADPS2) |
             (1 << ADPS1) |
             (1 << ADPS0);

    DIDR0 = (1 << ADC0D) | (1 << ADC1D);
}

/* Change channel, discard one conversion, then return a stable conversion. */
static uint16_t adc_read_stable(uint8_t channel)
{
    ADMUX = (ADMUX & 0xF0) | (channel & 0x0F);

    _delay_us(30);

    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC))
        ;

    /* First conversion after channel change is discarded. */
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC))
        ;

    return ADC;
}

/* ================================================================
   IO / BUTTON / LED
   ================================================================ */
static void io_init(void)
{
    /* Buttons are active LOW and use internal pull-ups. */
    DDRD &= ~((1 << BTN_MENU) | (1 << BTN_RESET));
    PORTD |= (1 << BTN_MENU) | (1 << BTN_RESET);

    /* LED is active LOW. */
    DDRD |= (1 << LED_STATUS);
    PORTD |= (1 << LED_STATUS);
}

static uint8_t button_pressed(uint8_t pin)
{
    return ((PIND & (1 << pin)) == 0);
}

static void status_led_on(void)
{
    PORTD &= ~(1 << LED_STATUS);
}

static void status_led_off(void)
{
    PORTD |= (1 << LED_STATUS);
}

/* ================================================================
   MEASUREMENT
   ================================================================ */
typedef struct
{
    uint16_t avg;
    uint16_t p2p;
    float rms_counts;
} adc_ac_t;

typedef struct
{
    float voltage;
    float current;
    float power;
    uint16_t v_avg;
    uint16_t i_avg;
    uint16_t v_p2p;
    uint16_t i_p2p;
} meter_t;

static void measure_adc_ac(uint8_t channel, adc_ac_t *result)
{
    uint16_t i;
    uint16_t adc_value;
    uint16_t min_value = 1023;
    uint16_t max_value = 0;

    uint32_t sum = 0;
    uint32_t sum_sq = 0;

    int16_t offset;
    int16_t centered;

    /* Pass 1: determine the DC bias and peak-to-peak noise/signal. */
    for (i = 0; i < NUM_SAMPLES; i++)
    {
        adc_value = adc_read_stable(channel);

        if (adc_value < min_value)
            min_value = adc_value;

        if (adc_value > max_value)
            max_value = adc_value;

        sum += adc_value;
        _delay_us(150);
    }

    offset = (int16_t)(sum / NUM_SAMPLES);

    /* Pass 2: calculate AC RMS around the measured bias. */
    for (i = 0; i < NUM_SAMPLES; i++)
    {
        adc_value = adc_read_stable(channel);
        centered = (int16_t)adc_value - offset;

        sum_sq += (uint32_t)((int32_t)centered * (int32_t)centered);
        _delay_us(150);
    }

    result->avg = (uint16_t)offset;
    result->p2p = max_value - min_value;
    result->rms_counts = sqrtf((float)sum_sq / (float)NUM_SAMPLES);
}

static void measure_meter(meter_t *m)
{
    adc_ac_t v_adc;
    adc_ac_t i_adc;
    float current_count_scale;

    measure_adc_ac(VOLT_ADC_CHANNEL, &v_adc);
    measure_adc_ac(CURR_ADC_CHANNEL, &i_adc);

    m->voltage = v_adc.rms_counts * VOLTAGE_CAL;

    current_count_scale =
        (ADC_VREF / ADC_COUNTS) *
        (1.0f / BURDEN_OHMS) *
        CT_RATIO *
        CURRENT_CAL *
        (1.0f / CT_TURNS);

    m->current = i_adc.rms_counts * current_count_scale;

    /* Remove false current when SCT waveform is only noise. */
    if (i_adc.p2p < CURRENT_NOISE_P2P_CUTOFF)
        m->current = 0.0f;

    /* Remove false voltage when ZMPT waveform is absent/noise only. */
    if (v_adc.p2p < VOLTAGE_NOISE_P2P_CUTOFF)
        m->voltage = 0.0f;

    /* Existing tested method: Vrms * Irms. */
    m->power = m->voltage * m->current;

    m->v_avg = v_adc.avg;
    m->i_avg = i_adc.avg;
    m->v_p2p = v_adc.p2p;
    m->i_p2p = i_adc.p2p;
}

/* ================================================================
   EEPROM ENERGY STORAGE
   ================================================================ */
typedef struct
{
    uint16_t magic;
    uint32_t energy_mwh;
    uint32_t energy_inverse;
} energy_eeprom_t;

energy_eeprom_t EEMEM ee_energy;

static uint32_t energy_to_mwh(float energy_wh)
{
    if (energy_wh <= 0.0f)
        return 0UL;

    return (uint32_t)(energy_wh * 1000.0f + 0.5f);
}

static void eeprom_save_energy(float energy_wh)
{
    energy_eeprom_t data;

    data.magic = EEPROM_MAGIC;
    data.energy_mwh = energy_to_mwh(energy_wh);
    data.energy_inverse = ~data.energy_mwh;

    eeprom_update_block(&data, &ee_energy, sizeof(data));
}

static float eeprom_load_energy(void)
{
    energy_eeprom_t data;

    eeprom_read_block(&data, &ee_energy, sizeof(data));

    if (data.magic != EEPROM_MAGIC)
        return 0.0f;

    if (data.energy_inverse != ~data.energy_mwh)
        return 0.0f;

    return ((float)data.energy_mwh) / 1000.0f;
}

/* ================================================================
   STATUS / LIMITS
   ================================================================ */
static uint8_t overload_active(const meter_t *m)
{
    if (m->current >= CURRENT_LIMIT_A)
        return 1;

    if (m->power >= POWER_LIMIT_W)
        return 1;

    return 0;
}

static uint8_t voltage_alarm_active(const meter_t *m)
{
    if (m->voltage < 100.0f)
        return 0;

    if (m->voltage < VOLTAGE_LOW_V)
        return 1;

    if (m->voltage > VOLTAGE_HIGH_V)
        return 1;

    return 0;
}

static void status_led_update(const meter_t *m, float energy_wh)
{
    uint32_t now = millis_get();

    /* No mains: LED OFF. */
    if (m->voltage < 100.0f)
    {
        status_led_off();
        return;
    }

    /* Highest priority: overload / abnormal voltage = fast blink. */
    if (overload_active(m) || voltage_alarm_active(m))
    {
        if (((now / 250UL) & 1UL) != 0UL)
            status_led_on();
        else
            status_led_off();

        return;
    }

    /* Energy limit reached = slow blink. */
    if (energy_wh >= ENERGY_LIMIT_WH)
    {
        if (((now / 1000UL) & 1UL) != 0UL)
            status_led_on();
        else
            status_led_off();

        return;
    }

    /* Normal operation = LED continuously ON. */
    status_led_on();
}

/* ================================================================
   BUTTON HANDLING
   ================================================================ */
static uint8_t screen = 0;
static uint32_t last_menu_event_ms = 0;
static uint32_t reset_press_start_ms = 0;
static uint8_t reset_action_done = 0;

static void reset_statistics(float *energy_wh,
                             float *max_current,
                             float *max_power)
{
    *energy_wh = 0.0f;
    *max_current = 0.0f;
    *max_power = 0.0f;

    eeprom_save_energy(0.0f);

    lcd_print_line(0, "Energy Reset");
    lcd_print_line(1, "Saved to EEPROM");
    _delay_ms(800);
}

static void handle_buttons(float *energy_wh,
                           float *max_current,
                           float *max_power)
{
    uint32_t now = millis_get();

    /* MENU: short press cycles through screens. */
    if (button_pressed(BTN_MENU))
    {
        if ((now - last_menu_event_ms) >= 300UL)
        {
            screen++;

            if (screen > 3)
                screen = 0;

            last_menu_event_ms = now;
        }
    }

    /* RESET: must be held for 2 seconds. */
    if (button_pressed(BTN_RESET))
    {
        if (reset_press_start_ms == 0UL)
        {
            reset_press_start_ms = now;
            reset_action_done = 0;
        }
        else if (!reset_action_done &&
                 (now - reset_press_start_ms) >= 2000UL)
        {
            reset_statistics(energy_wh, max_current, max_power);
            reset_action_done = 1;
        }
    }
    else
    {
        /* Button released. A short press does not reset energy. */
        if (reset_press_start_ms != 0UL && !reset_action_done)
        {
            if ((now - reset_press_start_ms) >= 80UL)
            {
                lcd_print_line(0, "Hold RESET 2s");
                lcd_print_line(1, "Energy unchanged");
                _delay_ms(600);
            }
        }

        reset_press_start_ms = 0UL;
        reset_action_done = 0;
    }
}

/* ================================================================
   DISPLAY
   ================================================================ */
static void update_display(const meter_t *m,
                           float energy_wh,
                           float max_current,
                           float max_power)
{
    char line1[17];
    char line2[17];

    uint16_t v10;
    uint16_t i100;
    uint16_t p10;
    uint32_t energy_mwh;
    uint32_t cost_x100;
    uint16_t max_i100;
    uint32_t max_p10;

    v10 = (uint16_t)(m->voltage * 10.0f + 0.5f);
    i100 = (uint16_t)(m->current * 100.0f + 0.5f);
    p10 = (uint16_t)(m->power * 10.0f + 0.5f);

    energy_mwh = energy_to_mwh(energy_wh);
    cost_x100 = (uint32_t)((energy_wh / 1000.0f) * COST_PER_KWH * 100.0f + 0.5f);

    max_i100 = (uint16_t)(max_current * 100.0f + 0.5f);
    max_p10 = (uint32_t)(max_power * 10.0f + 0.5f);

    if (screen == 0)
    {
        /* Main measurement screen */
        snprintf(line1, sizeof(line1),
                 "V:%3u.%1u I:%u.%02u",
                 v10 / 10,
                 v10 % 10,
                 i100 / 100,
                 i100 % 100);

        snprintf(line2, sizeof(line2),
                 "P:%4lu.%1luW",
                 (unsigned long)(p10 / 10),
                 (unsigned long)(p10 % 10));
    }
    else if (screen == 1)
    {
        /* Energy and estimated cost */
        snprintf(line1, sizeof(line1),
                 "E:%lu.%03lukWh",
                 (unsigned long)(energy_mwh / 1000000UL),
                 (unsigned long)((energy_mwh / 1000UL) % 1000UL));

        snprintf(line2, sizeof(line2),
                 "Cost:Rs %lu.%02lu",
                 (unsigned long)(cost_x100 / 100UL),
                 (unsigned long)(cost_x100 % 100UL));
    }
    else if (screen == 2)
    {
        /* Session maximums */
        snprintf(line1, sizeof(line1),
                 "MaxI:%u.%02uA",
                 max_i100 / 100,
                 max_i100 % 100);

        snprintf(line2, sizeof(line2),
                 "MaxP:%luW",
                 (unsigned long)(max_p10 / 10UL));
    }
    else
    {
        /* Status / alarm screen */
        if (overload_active(m))
        {
            snprintf(line1, sizeof(line1), "OVERLOAD!");
            snprintf(line2, sizeof(line2),
                     "I:%u.%02u P:%luW",
                     i100 / 100,
                     i100 % 100,
                     (unsigned long)(p10 / 10));
        }
        else if (voltage_alarm_active(m))
        {
            snprintf(line1, sizeof(line1), "VOLTAGE ALERT");
            snprintf(line2, sizeof(line2),
                     "V:%u.%1uV",
                     v10 / 10,
                     v10 % 10);
        }
        else if (m->voltage < 100.0f)
        {
            snprintf(line1, sizeof(line1), "NO MAINS");
            snprintf(line2, sizeof(line2), "Check ZMPT");
        }
        else if (energy_wh >= ENERGY_LIMIT_WH)
        {
            snprintf(line1, sizeof(line1), "ENERGY LIMIT");
            snprintf(line2, sizeof(line2),
                     "E:%lu.%03luWh",
                     (unsigned long)(energy_mwh / 1000UL),
                     (unsigned long)(energy_mwh % 1000UL));
        }
        else
        {
            snprintf(line1, sizeof(line1), "SYSTEM NORMAL");
            snprintf(line2, sizeof(line2), "Hold RESET 2s");
        }
    }

    lcd_print_line(0, line1);
    lcd_print_line(1, line2);
}

/* ================================================================
   MAIN
   ================================================================ */
int main(void)
{
    meter_t meter;

    float energy_wh;
    float max_current = 0.0f;
    float max_power = 0.0f;

    uint32_t last_time;
    uint32_t last_eeprom_save_ms;
    uint32_t last_saved_mwh;
    uint32_t now_time;
    uint32_t elapsed_ms;
    uint32_t current_mwh;

    i2c_init();
    lcd_init();
    adc_init();
    io_init();
    timer0_init();
    sei();

    /* Restore accumulated energy from EEPROM. */
    energy_wh = eeprom_load_energy();

    last_eeprom_save_ms = millis_get();
    last_saved_mwh = energy_to_mwh(energy_wh);
    last_time = millis_get();

    lcd_print_line(0, "AC Energy Meter");
    lcd_print_line(1, "Starting...");
    _delay_ms(1200);

    while (1)
    {
        /* Measure voltage/current using the tested RMS method. */
        measure_meter(&meter);

        now_time = millis_get();
        elapsed_ms = now_time - last_time;
        last_time = now_time;

        /* Protect energy integration against an unexpected long pause. */
        if (elapsed_ms > 5000UL)
            elapsed_ms = 0UL;

        energy_wh += meter.power * ((float)elapsed_ms / 3600000.0f);

        /* Track maximum values for this session / since last RESET. */
        if (meter.current > max_current)
            max_current = meter.current;

        if (meter.power > max_power)
            max_power = meter.power;

        /* Handle MENU and long-press RESET. */
        handle_buttons(&energy_wh, &max_current, &max_power);
        last_time = millis_get();

        /* Status LED: normal, energy limit, overload, voltage alarm. */
        status_led_update(&meter, energy_wh);

        /* Periodically save energy to EEPROM to survive power loss. */
        now_time = millis_get();
        current_mwh = energy_to_mwh(energy_wh);

        if ((now_time - last_eeprom_save_ms) >= EEPROM_SAVE_MS &&
            current_mwh != last_saved_mwh)
        {
            eeprom_save_energy(energy_wh);
            last_saved_mwh = current_mwh;
            last_eeprom_save_ms = now_time;
        }

        /* If energy was reset, the reset function already saved EEPROM.
           Only update the bookkeeping here to avoid a second EEPROM write. */
        if (current_mwh == 0UL && last_saved_mwh != 0UL)
        {
            last_saved_mwh = 0UL;
            last_eeprom_save_ms = now_time;
        }

        update_display(&meter, energy_wh, max_current, max_power);

        _delay_ms(100);
    }
}
