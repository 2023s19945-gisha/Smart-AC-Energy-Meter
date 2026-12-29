# Project development history

This chronology is based on the author's documented development discussion, final C source, KiCad project and photographs. It records the method and important lessons rather than claiming every intermediate build is retained.

| Stage | Implementation and learning |
|---|---|
| 1. MCU bring-up | ATmega328P tested with LED blinking and USBasp. Clock configuration and physical oscillator/ISP connections were investigated when programming failed. A new MCU at its factory internal clock was also tested before the 16 MHz external-clock design. |
| 2. LCD | Parallel HD44780 LCD tested first, then migrated to I²C backpack to reduce pin use. Confirmed SDA/SCL and device address; avoided shared ISP conflicts. |
| 3. Voltage sensor | Tested the ZMPT101B signal, bias and ADC count RMS. A reported 229 V reference and approximately 79.8 RMS counts informed the 2.870 calibration factor. |
| 4. Current sensor | Tested SCT-013 with burden and divider bias. Reported bias 2.44 V. Multiple primary passes improved sensitivity in low-wattage lamp experiments. Noise cutoff and calibration were adjusted; do not assume every reading came from the same firmware variant. |
| 5. Integrated firmware | Combined sensor measurement, RMS scaling, displayed apparent power/energy, two buttons and status LED. Timer0 ISR provided millisecond time base; EEPROM checkpoint and reset were added. |
| 6. Supply and PCB | Switched from development low-voltage power to intended HLK module supply. Designed KiCad schematic and board, source v1.2; reported rail 5.15 V and measured burden 214 Ω. Manually assembled hardware. |
| 7. Prototype testing | LCD live, maxima and system-status photographs and video show visible operation. Reported 100 W lamp and 1000 W iron observations, with low-power lamp uncertainty. |
| 8. Enclosure | Temporary housing photographed; improved white 3D-printed case visualized. No validated 3D model or mains enclosure was supplied. |
| 9. Repository verification | Preserved exact C and KiCad files; netlist check, ERC/DRC, photos, documentation, compatible build helper and host calculations added. A physical continuity and safety review remains necessary. |

## Design lessons

- Clock fuses, actual oscillator and build frequency must agree; do not try to solve missing hardware clock or ISP wiring with arbitrary fuse changes.
- ADC inputs must stay within their allowed range. A calculated CT scaling constant must match the actual burden, reference and primary passes.
- A lamp nameplate is not a reference instrument; product of rounded RMS measurements is not independent accuracy evidence.
- Mains electrical hazards persist even when load power wiring is off-PCB. A temporary case, DC power switch or firmware LED does not provide protection.
- The 15-minute EEPROM interval trades recent-data retention for write wear; it is not immediate save on power loss.
- Source-controlled design rules, build dependencies, raw test data and as-built photographs make a reproducible project stronger than a demonstration alone.
