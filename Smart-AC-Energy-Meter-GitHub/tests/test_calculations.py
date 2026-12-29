"""Host-side mathematical sanity checks only; not embedded firmware tests."""
import math
import unittest

class MeterMathTests(unittest.TestCase):
    def test_timer_tick(self):
        self.assertEqual(16_000_000 / (64 * (249 + 1)), 1000)

    def test_voltage_calibration(self):
        self.assertAlmostEqual(79.8 * 2.870, 229.026, places=3)

    def test_ct_turns_scaling(self):
        one = (5.15 / 1023) * 2000 / 214
        three = one / 3
        self.assertAlmostEqual(one, 3 * three)
        self.assertAlmostEqual(25 / (2 * math.sqrt(2)) * three, 0.139, places=3)
        self.assertAlmostEqual(25 / (2 * math.sqrt(2)) * one, 0.416, places=3)

    def test_photographed_power(self):
        self.assertAlmostEqual(223.4 * .21, 46.914, places=3)
        self.assertAlmostEqual(225.5 * .25, 56.375, places=3)

    def test_energy_units(self):
        self.assertAlmostEqual(100 * 3600000 / 3600000, 100)
        self.assertAlmostEqual(100 / 1000 * 60, 6)

if __name__ == "__main__":
    unittest.main()
