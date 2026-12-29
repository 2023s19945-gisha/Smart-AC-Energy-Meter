# Calculation checks

Run from the repository root:

```bash
python3 tests/test_calculations.py
```

Five host-side unit tests check the nominal timer frequency, reported voltage calibration, CT turn scaling/ideal cutoff, examples from real LCD photos and energy arithmetic. They passed in the documentation workspace. They do not execute AVR firmware or verify sensor hardware, electrical safety, EEPROM persistence, accuracy or real-power calculation.

The GitHub Actions workflow in `.github/workflows/firmware-ci.yml` will install the AVR compiler and run the build and host tests when triggered in GitHub. It has not run yet. It does not flash hardware.
