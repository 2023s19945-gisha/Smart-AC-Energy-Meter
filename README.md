# Smart AC Energy Meter

**ATmega328P-based embedded systems project** | Single-phase AC monitoring | Custom KiCad PCB | AVR C

This academic prototype measures AC voltage and current, estimates apparent power and accumulates apparent energy over time. A 16×2 LCD gives local feedback, two buttons navigate and reset measurements, and a red LED indicates operating status. The project demonstrates analog sensor interfacing, digital signal processing, interrupts, I²C communication, EEPROM persistence, PCB development and calibration.

<p align="center">
  <img src="media/photos/lcd_live_223v_47va.jpg" width="49%" alt="Actual prototype displaying 223.4 V, 0.21 A and 47.0 W on its LCD">
  <img src="media/photos/internal_assembly_ct_and_zmpt.jpg" width="37%" alt="Actual internal prototype assembly with populated PCB and current transformer">
</p>

*Actual prototype photographs. The W label on the original LCD represents an apparent-power estimate, not a certified real-power reading.*

> [!WARNING]
> **Educational prototype, not a mains-rated or revenue-grade product.** The HLK-PM01 primary and voltage-sensor primary involve potentially lethal mains voltage even though the load wiring is external to the PCB. Do not energize the exposed prototype or copy its temporary enclosure. Isolate mains and verify absence of voltage before work; have protection, wiring, earthing, insulation, clearances and enclosure reviewed by a competent electrical professional. The LED is informational only; it cannot disconnect a load. See [safety and design review](hardware/verification/DESIGN_REVIEW.md).

## Features

| Feature | Implemented approach |
|---|---|
| RMS voltage | ZMPT101B analog module; ADC0, offset removal, RMS and calibration |
| RMS current | SCT-013-000 CT, external burden and bias; ADC1 |
| Apparent power | Product of measured RMS voltage and current (VA) |
| Apparent energy | Integrate apparent power against elapsed milliseconds (VAh) |
| Display | 16×2 LCD controlled over I²C (7-bit address `0x27`) |
| Navigation | MENU (PD2), energy RESET (PD5), active-low buttons |
| Session statistics | Maximum measured current and apparent power |
| Limit indication | One active-low status LED; overload, abnormal voltage and energy threshold |
| Nonvolatile storage | Periodic EEPROM energy record with magic and inverse check |
| Time base | Timer0 Compare Match A ISR, nominal 1 ms |
| Development | AVR-GCC, USBasp ISP, KiCad 10 design files |

The firmware supplied in the original project archive is preserved byte-for-byte. Added build support, test calculations and verification reports are clearly separated from that baseline.

## Repository structure

```text
Smart-AC-Energy-Meter-GitHub/
├── README.md                        # Project overview and navigation
├── BUILD_AND_CALIBRATION.md          # Build, calibration and validation
├── FILE_INVENTORY.md                # File and provenance summary
├── CHANGELOG.md                     # Documentation and packaging changes
├── .github/workflows/               # Build and host-test CI (pending first run)
├── firmware/
│   ├── energy_meter_final.c         # Original project firmware
│   ├── Makefile                     # Added build helper
│   └── util/                        # New compatible TWI helper, not original library
├── hardware/
│   ├── kicad/                       # Original editable schematic and PCB
│   ├── exports/                     # KiCad PDF schematic and layer plots
│   ├── illustrations/               # Historical educational illustrations
│   ├── verification/                # Netlist, ERC, DRC and engineering review
│   ├── BOM.csv                      # Component list from schematic
│   └── enclosure/                   # Concept and safety requirements
├── docs/
│   ├── Smart_AC_Energy_Meter_Technical_Report.docx
│   ├── Smart_AC_Energy_Meter_Technical_Report.pdf
│   ├── PROJECT_DEVELOPMENT.md
│   ├── USER_GUIDE.md
│   ├── FIRMWARE_GUIDE.md
│   ├── TEST_RESULTS.md
│   └── archive/                     # Earlier presentation and report/manual
├── media/
│   ├── photos/                      # Renamed real prototype photographs
│   ├── concept/                     # Proposed 3D-printed design visualization
│   ├── video/                       # Actual demonstration
│   └── PHOTO_INDEX.md
└── tests/
    └── test_calculations.py         # Host-side math checks, not target tests
```

## System architecture

```mermaid
flowchart TD
  A["AC voltage sensing (ZMPT101B output)"] --> B["ADC0 / PC0"]
  C["CT + burden + bias"] --> D["ADC1 / PC1"]
  B --> E["ATmega328P: two-pass RMS"]
  D --> E
  E --> F["Calibrated Vrms and Irms"]
  F --> G["Apparent power and energy"]
  G --> H["LCD over I²C"]
  G --> I["Limit indication LED"]
  G --> J["EEPROM checkpoint"]
  K["Timer0 1 ms ISR"] --> G
  L["MENU and RESET"] --> H
```

The voltage module produces a scaled analog AC waveform centered near a DC level. The CT produces a secondary current proportional to primary AC current; its burden converts current to voltage. A resistor divider biases the CT signal near mid-supply so the single-ended ADC can sample both halves of the waveform. Firmware removes the measured DC offset before calculating RMS.

### Hardware connections (low-voltage signal map)

This table is derived from the supplied KiCad schematic netlist and checked against the original firmware. It is not a mains wiring guide.

| Function | Port | DIP pin | Schematic reference / notes |
|---|---|---:|---|
| Voltage signal | PC0 / ADC0 | 23 | J1 pin 3 through R1 10 kΩ; C4 4.7 nF, D1/D2 clamps on ADC0 |
| Current signal | PC1 / ADC1 | 24 | J3 pin 1 through R3 10 kΩ; C7 4.7 nF to GND |
| LCD SDA | PC4 / SDA | 27 | J4 pin 3 |
| LCD SCL | PC5 / SCL | 28 | J4 pin 4 |
| Menu | PD2 | 4 | SW3, active LOW |
| Energy reset | PD5 | 11 | SW2, active LOW; different from hardware RESET |
| LED | PD6 | 12 | D3 cathode; anode through R6 1 kΩ to +5 V |
| Hardware RESET | PC6 | 1 | R7 10 kΩ pull-up; J5 pin 5 |
| Crystal | PB6/PB7 | 9/10 | Y1; C10/C11 22 pF |
| Digital supply | VCC | 7 | Switched +5 V |
| Analog supply | AVCC | 20 | Same switched +5 V net in supplied schematic |
| ADC reference | AREF | 21 | C6 100 nF to GND; AVCC selected in code |
| Grounds | GND | 8, 22 | Logic GND |
| ISP MOSI/MISO/SCK | PB3/PB4/PB5 | 17/18/19 | J5 pins 1/9/7 respectively (PCB review required) |

**J4 LCD header:** pin 1 GND, pin 2 +5 V, pin 3 SDA, pin 4 SCL. J1 ZMPT connector: pins 1 and 2 are GND in the schematic, pin 3 analog output and pin 4 +5 V. Verify the physical module's markings instead of assuming its pin order. J3 connects the current-output CT across R2, with one secondary terminal referenced to the bias node (R4/R5). The exact component values and footprints are in [BOM.csv](hardware/BOM.csv).

### PCB and circuit files

- [Editable KiCad schematic](hardware/kicad/energy_meter_v1_2.kicad_sch), [PCB layout](hardware/kicad/energy_meter_v1_2.kicad_pcb)
- [Schematic PDF](hardware/exports/energy_meter_schematic.pdf), [front copper](hardware/exports/kicad_front_copper.pdf), [front silkscreen](hardware/exports/kicad_front_silkscreen.pdf)
- [Engineering design review](hardware/verification/DESIGN_REVIEW.md) — 3 ERC errors and 5 unconnected PCB items, plus warnings; no fabrication approval.
- [Full exported netlist](hardware/verification/energy_meter_netlist.xml), [ERC JSON](hardware/verification/erc.json), [DRC JSON](hardware/verification/drc.json)

The supplied files are KiCad 10 format, with no original `.kicad_pro`. Open the schematic and PCB directly in a compatible version; project-specific fabrication rules were not supplied. Historical educational graphics are in `hardware/illustrations/`; use the actual KiCad sources rather than the graphics to check connectivity.

## How the measurement works

### RMS and calibration

For each channel the firmware first collects 1000 samples to calculate DC offset and peak-to-peak range. A second 1000-sample pass calculates:

```text
offset = sum(samples) / N
RMS_counts = sqrt(sum((sample - offset)^2) / N)
Vrms = voltage_RMS_counts × VOLTAGE_CAL
Irms = current_RMS_counts × (ADC_VREF / 1023) × CT_RATIO
       × CURRENT_CAL / (BURDEN_OHMS × CT_TURNS)
```

The ADC is 10-bit, uses AVCC as reference and uses a 128 prescaler at 16 MHz. The firmware discards the first conversion after selecting the channel, and rejects small peak-to-peak signals to reduce phantom readings.

| Baseline variable | Value | Meaning |
|---|---:|---|
| `VOLTAGE_CAL` | 2.870 | Volts per RMS ADC count, empirically calibrated |
| `CURRENT_CAL` | 1.000 | Empirical current multiplier |
| `CT_TURNS` | 3.0 | Effective number of primary passes through CT |
| `CT_RATIO` | 2000 | Assumed 100 A:50 mA current-output CT ratio |
| `BURDEN_OHMS` | 214 Ω | Reported measurement of nominal 220 Ω resistor |
| `ADC_VREF` | 5.15 V | Reported supply/reference assumption |
| Noise cutoffs | V:30, I:25 counts p-p | Signals below cutoff are set to zero |

**CT turns must agree with the physical installation.** With three passes, low-current sensitivity improves but headroom decreases. With one pass, signal amplitude is one-third for the same primary current; the cutoff and calibration must be evaluated again. At the documented 25-count threshold, an ideal sine-wave current is suppressed below about 0.14 A with three passes or 0.42 A with one pass. Test actual noise and waveform clipping; this calculation is not a minimum-current specification.

### Power, energy, time and cost

```text
S (VA) = Vrms × Irms
E_app (VAh) += S × elapsed_ms / 3,600,000
Cost estimate = E_app(kVAh) × example tariff (Rs 60/unit)
```

For near-unity power factor, VA approximates W and VAh approximates Wh. For motors, fans and LED lamps, the difference can be material: real power is the mean of simultaneous v(t) × i(t), and PF = P/S. The legacy LCD uses W and kWh labels; treat these as apparent estimates under the current algorithm. The cost is a flat-rate illustration, not an actual utility bill.

Timer0 CTC generates a nominal 1 ms interrupt at 16 MHz: 16,000,000 / 64 / (249 + 1) = 1000 Hz. The ISR advances the time counter; ADC conversions, display refresh and buttons run in the main loop. A future timer-driven paired ADC implementation would enable phase-corrected real power. The current code also reassigns its previous timestamp after button handling, omitting some elapsed time; see the [firmware guide](docs/FIRMWARE_GUIDE.md).

## Operating screens

<table>
<tr><td><img src="media/photos/lcd_live_223v_47va.jpg" width="100%" alt="Live measurement screen"><b>Live readings:</b> 223.4 V / 0.21 A / displayed 47.0 W.</td><td><img src="media/photos/lcd_session_maxima.jpg" width="100%" alt="Session maxima screen"><b>Maximums:</b> 0.23 A and displayed 50 W.</td></tr>
<tr><td><img src="media/photos/lcd_system_normal.jpg" width="100%" alt="System normal status screen"><b>Status:</b> SYSTEM NORMAL; hold RESET 2 s.</td><td><img src="media/photos/lcd_live_225v_56va.jpg" width="100%" alt="Additional live readings"><b>Additional actual observation:</b> 225.5 V / 0.25 A / displayed 56.3 W.</td></tr>
</table>

The checked-in code cycles **live → energy/cost → maxima → status**. The planned concept includes an energy/time screen, which is **not** implemented by the supplied baseline source. A short MENU press advances the display if sampled by the loop. Hold the energy RESET button for about two seconds as sampled by firmware to clear energy and maxima and save zero.

| Condition in supplied code | LED |
|---|---|
| Below 100 V measured | Off |
| Current ≥ 5 A or apparent power ≥ 1000 VA; or voltage below 200 V (but ≥100 V) or above 250 V | Fast blink, nominal 250 ms phase |
| Apparent accumulated energy ≥ 100 VAh (assuming PF≈1, 0.1 kWh) | Slow blink, nominal 1000 ms phase |
| Normal | Steady on |

Blink phases are evaluated by the main loop, not driven directly by the ISR; slow measurements can delay or alias the blinking. Alarm thresholds are not safe operating ratings or automatic protection.

EEPROM saves approximately every 15 minutes when accumulated energy changes. An abrupt power cut before a save can lose the newest interval. Flashing a new program can erase EEPROM depending on fuses. The magic and inverse check detect some corrupt records, but a torn save can still cause a reset to zero.

## Testing and calibration

Actual photographed readings and historical test observations:

| Evidence | Voltage | Current | Legacy LCD power | Notes |
|---|---:|---:|---:|---|
| Live photo | 223.4 V | 0.21 A | 47.0 W | Product of rounded values ≈ 46.9 VA |
| Additional live photo | 225.5 V | 0.25 A | 56.3 W | Product ≈ 56.4 VA |
| Video frame | 226.4 V | 0.04 A | 9.6 W | Historical build/CT configuration not confirmed |
| 100 W lamp, reported | ~229 V | ~0.44 A | — | Nominal P/V estimate ~0.437 A |
| 1000 W iron, reported | ~237 V | ~4.8 A | ~1120 W | Rounded product ~1138 VA; no reference-wattmeter comparison |
| 12 W lamp, reported | — | ~0.07–0.09 A | — | Earlier low-current configuration |

These are prototype observations, not a calibrated uncertainty or accuracy specification. The older low-current observations may reflect different cutoffs, calibration and primary-turn configurations. See [test results and planned validation](docs/TEST_RESULTS.md) and [calibration instructions](BUILD_AND_CALIBRATION.md).

## Build and programming

Original C source: [energy_meter_final.c](firmware/energy_meter_final.c). The new Makefile and small TWI compatibility helper are included because the original I²C source and Makefile were not supplied. They have not been compiled or hardware-tested in this workspace (AVR toolchain unavailable); a Makefile dry run resolves all source paths.

For Linux with the AVR toolchain installed:

```bash
sudo apt install gcc-avr avr-libc binutils-avr avrdude make
cd firmware
make clean
make
# ONLY when mains is physically disconnected and the target is safely low-voltage powered:
make program
```

A GitHub Actions workflow is included to compile the firmware and run the host math checks on GitHub; its first run is pending. Before programming, read and verify existing fuse settings and the chip's clock. Do not blindly write fuses or override signature failures. Use USBasp slow-clock hardware support or updated programmer firmware if required. An old USBasp SCK warning is different from a target-not-responding failure. Back up EEPROM if stored data matters. See [build and calibration](BUILD_AND_CALIBRATION.md).

## Prototype gallery and future enclosure

| Hardware development | Temporary assembly |
|---|---|
| ![Built PCB](media/photos/assembled_pcb_top_view.jpg) | ![Existing temporary enclosure](media/photos/temporary_enclosure_top_view.jpg) |
| Built PCB with HLK-PM01, DIP socket, passives and connectors | Original temporary enclosure, not approved for unattended mains use |

### Planned 3D-printed enclosure (visualization only)

![Proposed white 3D printed enclosure with four LCD mockups](media/concept/proposed_3d_printed_enclosure.webp)

The visualization illustrates the intended socket, LED, two buttons and LCD placement. It is **not a photograph of a finished printed product**, a safety approval, or independent evidence of the displayed energy/time figures. No STL/STEP/CAD enclosure geometry was supplied. See [mechanical design requirements](hardware/enclosure/README.md).

[All renamed photo descriptions](media/PHOTO_INDEX.md) · [Original demonstration video](media/video/prototype_demonstration.mp4)

## Documentation and next steps

- [Illustrated technical report (Word)](docs/Smart_AC_Energy_Meter_Technical_Report.docx) · [PDF](docs/Smart_AC_Energy_Meter_Technical_Report.pdf)
- [Development history](docs/PROJECT_DEVELOPMENT.md) · [User guide](docs/USER_GUIDE.md), [Firmware explanation](docs/FIRMWARE_GUIDE.md), [Test records](docs/TEST_RESULTS.md)
- [Earlier presentation](docs/archive/Original_Project_Presentation.pptx)
- [Full original technical report (historical)](docs/archive/Original_Technical_Report_Photo_Ready.docx), with complete source appendix; old photo placeholders and older statements are superseded by this release's documentation.
- [Changelog](CHANGELOG.md) and [inventory](FILE_INVENTORY.md)

Priorities for future revisions: resolve PCB DRC, have a qualified person review the mains and insulation design, verify the exact CT and analog waveform headroom, improve timing and EEPROM journaling, implement true real power and power factor, and design a compliant enclosure. Add energy/time and logging only after implementation and testing.

## Upload to GitHub

Extract the ZIP, open the folder, and create an empty GitHub repository. Upload **the extracted folder contents**, not the ZIP. Alternatively:

```bash
git init
git add .
git commit -m "Document Smart AC Energy Meter prototype"
git branch -M main
git remote add origin https://github.com/YOUR-USERNAME/smart-ac-energy-meter.git
git push -u origin main
```

Replace the remote with your own repository URL. Review the archive and photo gallery before publishing. No license was chosen by the project author; do not assume redistribution permission. Select a license only after confirming ownership of all included material.

## References

- Microchip, [ATmega328P product page and datasheet](https://www.microchip.com/en-us/product/ATmega328P)
- OpenEnergyMonitor, [Current transformer introduction and secondary safety](https://docs.openenergymonitor.org/electricity-monitoring/ct-sensors/introduction.html)
- HSE, [Work on electrical equipment — isolation and competent persons](https://www.hse.gov.uk/ELECTRICITY/withequip.htm)
- Project evidence: original firmware, KiCad schematic/PCB, user-supplied photos/video, historical calibration observations and earlier presentation.
