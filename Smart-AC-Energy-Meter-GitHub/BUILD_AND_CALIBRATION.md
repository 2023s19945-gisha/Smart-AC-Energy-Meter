# Build and calibration

## Build the supplied baseline

The preserved source is [energy_meter_final.c](firmware/energy_meter_final.c), with `F_CPU=16000000UL`. A new [Makefile](firmware/Makefile) compiles it with a small compatible hardware TWI driver in `firmware/util/`. The original library files and Makefile were absent. This replacement implements the four required calls and bounded waits, at 100 kHz, with external SDA/SCL pull-ups. It has not been compiled on an AVR toolchain or tested on your target; if you have the original known-working library, preserve it in a separate branch and compare.

```bash
sudo apt install gcc-avr avr-libc binutils-avr avrdude make
cd firmware
make clean
make
make size
```

The dry run `make -n all program` succeeded and resolves the correct C/header and output filename. The workspace has no AVR-GCC, so there is no verified HEX output. Flash using `make program` **only after physically isolating mains and safely powering the low-voltage target**. USBasp must be correctly oriented. Read the device signature and fuse bytes beforehand; confirm the external 16 MHz crystal and matching fuse arrangement. Do not write generic fuse bytes; confirm reset/SPI programming and BOD/EESAVE choices using the device datasheet. Flash erase may remove EEPROM depending on EESAVE. Save data separately if needed.

If an old USBasp cannot set SCK, use the programmer's slow-clock jumper or updated firmware as appropriate. A target-not-answering error indicates the ISP session failed; check supplied power, ground, reset, MOSI/MISO/SCK and clock. The PCB DRC reports SCK and MISO unconnected; see [design review](hardware/verification/DESIGN_REVIEW.md). Do not use `-F` to force a bad signature.

## Calibration workflow

Use a qualified, safely enclosed test arrangement and a trusted true-RMS reference meter. Never adjust a sensor or move a CT on exposed live conductors. Safer initial verification uses isolated low-voltage waveform sources.

1. Confirm the CT model, number of primary passes, burden resistance and actual ADC reference voltage; record configuration and raw signal range.
2. Confirm ZMPT output bias and both analog inputs remain in their permitted ADC range over the intended range. Check for clipping and offset drift.
3. Record reference voltage and displayed voltage over multiple conditions. Revised voltage factor = old factor × reference / displayed.
4. Record reference current and displayed current (nonzero reading), then revised current factor = old factor × reference / displayed. Use the actual CT turn count in firmware. Tune noise rejection from data, not to force an expected value.
5. Verify zero-load noise, repeatability, low-current response and upper range headroom. A non-unity-PF appliance requires comparison against a reference apparent-power reading, not rated watts.
6. Validate elapsed-time integration against a known-duration reference under a stable load. Record EEPROM checkpoint and restore behavior after safe low-voltage power cycling. Run LED alarm tests using isolated signal simulation or a temporary lower threshold, not by intentionally overloading the circuit.

| Parameter | Supplied code |
|---|---:|
| VOLTAGE_CAL | 2.870 |
| CURRENT_CAL | 1.000 |
| CT_TURNS | 3.0 |
| CT_RATIO | 2000 |
| BURDEN_OHMS | 214 |
| ADC_VREF | 5.15 V |
| Current p-p cutoff | 25 counts |
| Voltage p-p cutoff | 30 counts |

The 3-turn configuration has approximately 0.01568 A per RMS count. One turn has approximately 0.04705 A/count, with a higher noise floor in current units. At 25 counts p-p and an ideal sinewave, cutoff corresponds to about 0.139 A/0.416 A respectively. These are theoretical relationships, not a guaranteed accuracy or current range.

Use [test records](docs/TEST_RESULTS.md) to log the actual data and [firmware guide](docs/FIRMWARE_GUIDE.md) for implementation details.
