# Firmware engineering guide

The exact original source is [energy_meter_final.c](../firmware/energy_meter_final.c). All hardware functions use AVR registers, not Arduino libraries.

| Function or module | How it works |
|---|---|
| `timer0_init` and `ISR(TIMER0_COMPA_vect)` | CTC, /64, OCR0A=249, nominal 1 ms tick at 16 MHz. ISR increments volatile g_ms. |
| `millis_get` | Reads 32-bit time with interrupts briefly disabled; current function always re-enables interrupts. Future change: use ATOMIC_RESTORESTATE. |
| `adc_init` | AVCC reference, ADC enabled, /128 prescale, digital inputs disabled on PC0/PC1. |
| `adc_read_stable` | Select channel, 30 µs pause, discard first conversion, read second. |
| `measure_adc_ac` | Two passes of 1000 samples per channel: mean/min/max then centered RMS. |
| `measure_meter` | Applies voltage and CT calibrations, peak-to-peak cutoffs, and apparent power product. |
| LCD functions | Translate each 8-bit HD44780 instruction/data into two nibbles, pulse EN through I²C expander and format fixed-length lines. |
| `handle_buttons` | Uses internal pull-ups, checks active-low MENU and RESET. MENU repeats if held, RESET requires ~2 s sampled duration. |
| `status_led_update` | Normal/slow/fast/off priority. Uses time counter but called only after each blocking measurement. |
| EEPROM routines | Store magic 0x4D45, unsigned mWh-equivalent count and bitwise inverse. Restore only if checks pass. |
| `main` | Initialize, restore, measure, integrate, update max, buttons, LED, EEPROM, LCD, delay. |

## Important limitations and recommended changes

The supplied firmware operates as documented, but it is not independently hardware-tested in this repository revision. Keep baseline unchanged and implement fixes on a new branch.

- Real power: replace sequential RMS-only sampling with a deterministic paired V/I sample schedule, compensate sensor/filter phase and compute mean of v×i, PF=P/(Vrms×Irms). Keep apparent power as VA.
- Timing: measure complete elapsed time between measurement epochs. The original `last_time = millis_get()` after buttons omits time; startup display is also included in first interval. Integrate using a validated window or time-weighted samples, not an assumed constant load across all operations.
- Responsiveness: use a timer ISR or scheduled state machine for LED phases and button debounce; keep I²C, EEPROM and expensive math outside ISRs. Current nominal 250 ms fast and 1000 ms slow LED phases may alias due to long sequential acquisition (~1.5 s before display overhead).
- Button: use a debounced press-edge event, not repeated level reading. Do not rely on the current polling for short taps.
- EEPROM: periodic 15-minute saves can lose recent energy; a single slot can be torn during power loss. A two-slot versioned journal with checksum and commit-last marker plus a verified power-fail strategy would improve data integrity; choose write intervals from endurance needs and test. Do not reduce save interval indiscriminately.
- Measurement validity: record raw min/max and offset; add explicit clipping and sensor-disconnected indicators, calibrate across range, and compare against certified instruments. Voltage signal cutoff and 100 V display/LED rule can treat undervoltage as 'no mains'.
- Display integer format: legacy labels W and kWh should be VA and kVAh for the current method. Use 32-bit power fixed-point for display rather than uint16_t p10 to avoid overflow at high readings; format to 16 chars.
- Cost: use a user-set tariff and describe it as an approximation, not actual Sri Lankan bill calculation. True energy, block tariffs and charges need separate treatment.
- Clock: validate real 16 MHz oscillator and fuse choices; verify BOD and EESAVE behavior from actual configuration rather than assuming.
- Planned time screen: the supplied source shows energy + cost, not elapsed session time; add a separate display screen only after verified timekeeping.

## TWI addition

The added `util/i2cmaster.h` and `util/twimaster.c` are a new API-compatible helper, not the original library. They use hardware TWI status and time-bounded waits for start/write/stop. The original application ignores return codes, so LCD failure handling remains a future change. A build dry-run resolved paths; actual AVR compilation and hardware tests are pending.
