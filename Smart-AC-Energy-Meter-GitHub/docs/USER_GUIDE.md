# User guide

The meter is an educational prototype, not a certified electricity meter. Use only in an appropriately rated and reviewed enclosure and test arrangement. Never operate with exposed live wiring. The display and LED are software observations, not evidence that a circuit is safe or disconnected.

## Controls

- **MENU** (PD2): cycle live V/I/P → energy and approximate cost → session maxima → status. A short tap may be missed because the baseline polls after measuring; holding can cycle more than once.
- **Energy RESET** (PD5): hold for roughly two seconds (as sampled by the main loop); resets energy and session maxima and writes zero to EEPROM. It does not reset the MCU hardware.
- **Status LED**: steady on normal, slow blink energy threshold, fast blink voltage/overload threshold, off below 100 V measured. It cannot switch off the load.
- **5 V switch**: controls electronics only; it is not mains isolation.

| Operating view | Meaning |
|---|---|
| V / I / P | RMS voltage (V), RMS current (A), apparent power labelled W in original firmware |
| E / Cost | Apparent accumulated energy labelled kWh and flat-rate illustrative cost |
| MaxI / MaxP | Highest current/apparent-power values since reset or startup |
| Status | System normal, energy limit, overload, abnormal voltage or no mains according to software |

Start with the low-voltage bench test and use safe isolated input signals. Have a competent person approve any mains-side setup. Verify readings against a trusted meter; compare apparent power rather than assuming the display is a true wattmeter for all loads. Avoid intentionally overloading the unit to test alarms; simulate measurements or temporarily change thresholds in test firmware. Power failure can lose data since the last 15-minute checkpoint.

See [real screen photos](../media/PHOTO_INDEX.md), [verification](../hardware/verification/DESIGN_REVIEW.md) and [calibration](../BUILD_AND_CALIBRATION.md).
