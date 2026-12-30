import unittest

from tools.resource_allocation_500_uah import CAP, PRESETS, calculate


class ResourceAllocationTests(unittest.TestCase):
    def test_balanced_default_uses_full_cap(self) -> None:
        result = calculate()
        self.assertEqual(result["cap"], CAP)
        self.assertEqual(result["total"], 500)
        self.assertEqual(result["remaining"], 0)
        self.assertTrue(result["within_budget"])

    def test_all_presets_have_expected_category_count(self) -> None:
        for preset in PRESETS:
            with self.subTest(preset=preset):
                result = calculate(preset)
                self.assertEqual(len(result["allocations"]), 6)
                self.assertEqual(result["total"], sum(PRESETS[preset]))

    def test_override_and_remaining(self) -> None:
        result = calculate("balanced", ["groceries_core=300", "transit_pool=100"])
        self.assertEqual(result["total"], 500)
        self.assertEqual(result["remaining"], 0)

    def test_overage_is_reported_without_silent_clamping(self) -> None:
        result = calculate("balanced", ["groceries_core=400"])
        self.assertEqual(result["total"], 620)
        self.assertEqual(result["overage"], 120)
        self.assertFalse(result["within_budget"])

    def test_unknown_category_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            calculate("balanced", ["misc=10"])

    def test_non_step_amount_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            calculate("balanced", ["groceries_core=111"])

    def test_negative_cap_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            calculate(cap=-1)


if __name__ == "__main__":
    unittest.main()
