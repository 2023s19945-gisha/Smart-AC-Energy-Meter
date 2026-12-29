# Hardware engineering review

## Scope and status

Source: supplied KiCad v1.2 schematic and PCB files (unchanged), checked with KiCad 10.0.8 using its installed standard libraries and default rule settings. The original `.kicad_pro` and custom rules were not supplied. Results are a computer-assisted review, **not a mains safety, manufacturing or physical continuity certification**.

## Automated checks

| Check | Result |
|---|---|
| ERC | 3 power input not driven errors; 1 symbol mismatch warning |
| DRC | 5 unconnected items (errors); 233 separate warnings |
| Warnings by type | 199 silk-over-copper, 31 library footprint mismatches, 2 silk overlaps, 1 dangling track |
| Source parity | Netlist verified against firmware pin map; PCB schematic-parity check not performed |

Raw reports: [ERC JSON](erc.json), [DRC JSON](drc.json), [netlist XML](energy_meter_netlist.xml).

### Action list

1. **Unconnected items:** three GND track pairs, U1 pin 19 to J5 pin 7 (SCK), and U1 pin 18 to J5 pin 9 (MISO). Verify continuity with power disconnected; if hand-wired jumpers exist on the physical board, represent them explicitly in KiCad or route the missing nets. Re-run DRC.
2. **Power pins:** PS1 AC/L and AC/N and U1 VCC are reported not driven. Verify the actual power sources, then use appropriate symbol power classifications or PWR_FLAG for externally supplied nets. Do not dismiss electrically significant errors with flags.
3. **Symbol mismatch:** HLK-PM01 embedded symbol differs from current library copy. Compare physical pin numbering and datasheet before updating; don't blindly replace.
4. **Footprint mismatch warnings:** many footprints were manually edited (e.g., pad/drill changes may explain differences). Inspect each footprint and document the modifications in a local library. Verify plated-hole size, annular ring, spacing and component fit with the fabricator.
5. **Silkscreen and dangling track:** move or shorten printing that intrudes on mask openings, remove overlaps and check the dangling GND track. Repeat DRC with actual manufacturer-specific rules.

## Circuit findings and improvement priorities

- **Pin map:** ADC0 PC0/pin 23, ADC1 PC1/pin 24, SDA pin 27, SCL pin 28, MENU PD2/pin 4, energy RESET PD5/pin 11 and LED PD6/pin 12 agree in schematic and C code. J5 is a 2×5 ISP header: MOSI 1, VCC 2, pin 3 unused, GND 4/6/8/10, RESET 5, SCK 7, MISO 9. Verify cable pin 1 orientation and the flagged physical connections.
- **AC/DC:** PS1 receives mains on J2; the 5 V output passes through the inductor before SW1. SW1 is only a DC-side switch; it does not isolate mains. AVCC and VCC share the switched 5 V net, not a dedicated AVCC filter. C5 decouples that rail, C6 decouples AREF. Check switch and inductor ratings and supply surge behavior.
- **Voltage and current protection:** D1/D2 clamp ADC0, not ADC1. Do not assume the current input is adequately protected. R2 connects across CT secondary and the bias divider references one terminal. A qualified design must address CT disconnection/overvoltage at the sensor, burden rating and saturation, and ADC1 fault/clamp compatibility without clipping normal signals. A board-mounted burden cannot protect an unplugged CT.
- **CT burden headroom:** the nominal 220 Ω is reported as 214 Ω. At 100 A with a 2000:1 CT, 50 mA secondary gives 0.535 W in 214 Ω (ideal); this is not an approved operating point. Three turns reduce primary headroom. For 4.8 A with three passes, the ideal secondary burden peak is 4.8 × 3 × 214 × √2 / 2000 ≈ 2.18 V. With a 2.44 V mid-bias and 5.15 V supply, this is close to the lower rail and should be checked with safe isolated signals, not assumed accurate. No validated maximum current rating.
- **Mains wiring:** external high-current wiring avoids signal-board current traces, but PS1 primary pads and external voltage sensor still involve mains. A separate electronics protection branch, properly rated load protection, connectors, earthing, strain relief, insulating barriers, clearances and enclosure must be engineered and checked against applicable standards by a competent person. Do not place the load behind a fuse intended solely for electronics. No mains-rated design or approved component ratings are established by these files.
- **Temporary enclosure:** exposed openings and wiring are visible in supplied photos. They document development, not safe use. The future 3D enclosure visual does not establish mechanical fit, flame resistance or touch protection.

## Verification plan

1. Start with the disconnected board; compare schematic to physical board and verify nets, polarity, resistor/cap values and socket orientation.
2. Power only the isolated low-voltage section from a suitable current-limited source; test LCD, ADC bias, buttons and LED with safe low-voltage signals. Never attach a programmer/computer while exposed mains is connected.
3. Resolve electrical/physical design issues in a new KiCad revision, not the preserved baseline; record jumper fixes and rule settings.
4. Obtain qualified mains-side and enclosure review before any energized use. Use appropriate reference instruments and approved test arrangements only.
5. Record calibration and test results, including instrument identity and uncertainty, and confirm measurement limits.

References: [Microchip ATmega328P](https://www.microchip.com/en-us/product/ATmega328P); [CT secondary safety](https://docs.openenergymonitor.org/electricity-monitoring/ct-sensors/introduction.html); [electrical equipment safe isolation](https://www.hse.gov.uk/ELECTRICITY/withequip.htm).
