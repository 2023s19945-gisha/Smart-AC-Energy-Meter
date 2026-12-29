# Prototype observations and validation

## Direct photo and video evidence

| Source | Voltage | Current | Displayed power | Product of rounded V×I |
|---|---:|---:|---:|---:|
| [Live screen](../media/photos/lcd_live_223v_47va.jpg) | 223.4 V | 0.21 A | 47.0 W-labelled | 46.914 VA |
| [Another live screen](../media/photos/lcd_live_225v_56va.jpg) | 225.5 V | 0.25 A | 56.3 W-labelled | 56.375 VA |
| [Video at about 1 s](../media/video/prototype_demonstration.mp4) | 226.4 V | 0.04 A | 9.6 W-labelled | 9.056 VA |
| [Maximum screen](../media/photos/lcd_session_maxima.jpg) | — | 0.23 A max | 50 W-labelled max | — |
| [Status](../media/photos/lcd_system_normal.jpg) | — | — | SYSTEM NORMAL | — |

The readings are direct observations of the display; products of rounded values illustrate internal consistency only. The low-current video and older tests may use different firmware configuration. No synchronized reference instrument records, instrument serial numbers or uncertainty measurements were supplied. Do not derive a certified accuracy percentage from these data.

## Historical calibration discussion (author-reported)

| Load / event | Result | Interpretation |
|---|---|---|
| Reference AC voltage | 229 V | Used during voltage calibration, raw RMS observation 79.8 counts (~2.87 V/count). |
| CT bias | 2.44 V at earlier stage | Close to mid-rail; final stage reportedly 5.15 V supply. Recheck current bias before calibration. |
| 9 W and 12 W lamps, earlier 3 passes | ~0.04 A and 0.05 A with earlier CURRENT_CAL 0.60 | Nameplate P/V is an estimate only; lamps may have non-unity PF. |
| 12 W lamp at later settings | ~0.07–0.09 A | Low-current response uncertain. |
| 100 W lamp | ~229 V, 0.44 A | Nominal 100/229 ≈0.437 A; not an independent reference current. |
| 1000 W iron | ~237 V, 4.8 A, ~1120 W-labelled | Near upper discussion range; rounded product 1137.6 VA, possible clipping and physical configuration uncertainty. |

Supply 5.15 V and burden 214 Ω reported by author. The committed code uses three passes; no final test log demonstrates the same exact configuration for every reading. The intended range was roughly 30–1000 W but this is a test goal, not a validated rating.

## Record further tests

Use a suitably isolated and professionally reviewed test arrangement. Start with low-voltage signal injection. Record data under steady conditions and repeat for variance.

| Test | Reference V | Reference A | Reference VA/W | Meter V | Meter A | Meter VA | Conditions / outcome |
|---|---|---|---|---|---|---|---|
| Zero-input/no-load | | | | | | | |
| Low-level signal | | | | | | | |
| Mid-range signal | | | | | | | |
| Upper validated range | | | | | | | |
| Energy time integration | | | | | | | |
| LED threshold simulation | | | | | | | |
| EEPROM checkpoint / restore | | | | | | | |

For a nonzero measured reference, absolute percentage deviation = |meter − reference| / |reference| × 100. Use a real reference value and matching quantity (VA vs W), not a guessed wattage. Review uncertainty, clipping, waveform shape, burden/CT rating, time-window loss and ambient effects.
