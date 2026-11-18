"""Tests that touch the real Linux kernel. Skipped automatically on other platforms."""
import unittest
from processpulse.experiments import capabilities, cpu_nice_experiment, demand_paging_experiment
from processpulse.monitor import ancestry, process_detail
from processpulse.waitfor import find_cycle, run_thread_deadlock
import os

LINUX = capabilities()["experiments_available"]


class WaitForGraphTests(unittest.TestCase):          # pure logic, runs everywhere
    def test_two_node_cycle(self):
        self.assertEqual(sorted(find_cycle({"T1": "T2", "T2": "T1"})), ["T1", "T2"])

    def test_chain_without_cycle(self):
        self.assertIsNone(find_cycle({"T1": "T2", "T2": "T3"}))

    def test_cycle_not_including_start(self):
        self.assertEqual(sorted(find_cycle({"X": "A", "A": "B", "B": "A"})), ["A", "B"])


class ThreadDeadlockTests(unittest.TestCase):
    def test_opposite_lock_order_deadlocks_and_is_detected(self):
        r = run_thread_deadlock("deadlock")
        self.assertTrue(r["deadlock_detected"])
        self.assertEqual(sorted(r["detection"]["cycle"]), ["T1", "T2"])
        self.assertEqual(len(r["completed"]) + len(r["aborted"]), 2)   # recovery freed both threads

    def test_same_lock_order_never_deadlocks(self):
        r = run_thread_deadlock("ordered")
        self.assertFalse(r["deadlock_detected"])
        self.assertEqual(r["completed"], ["T1", "T2"])

    def test_bad_mode(self):
        with self.assertRaises(ValueError):
            run_thread_deadlock("nope")


@unittest.skipUnless(LINUX, "real-kernel experiments need Linux")
class RealKernelTests(unittest.TestCase):
    def test_demand_paging_faults_equal_pages_touched(self):
        r = demand_paging_experiment(1000)
        self.assertLessEqual(r["after_mmap"]["new_faults"], 5)              # mmap alone: ~no faults
        self.assertAlmostEqual(r["first_touch"]["new_faults"], 1000, delta=10)
        self.assertLessEqual(r["second_touch"]["new_faults"], 5)            # already resident

    def test_nice_values_change_real_cpu_share(self):
        r = cpu_nice_experiment([0, 10], seconds=2)
        hi, lo = r["rows"]
        self.assertGreater(hi["measured_share"], lo["measured_share"] * 3)  # formula says ~9x
        self.assertLess(r["max_error_vs_formula"], 8)                       # generous: CI machines are noisy

    def test_cpu_experiment_validation(self):
        with self.assertRaises(ValueError):
            cpu_nice_experiment([0])
        with self.assertRaises(ValueError):
            cpu_nice_experiment([0, -5])

    def test_process_detail_and_ancestry(self):
        d = process_detail(os.getpid())
        self.assertEqual(d["pid"], os.getpid())
        self.assertGreater(d["minor_faults"], 0)
        self.assertEqual(ancestry()[0]["pid"], os.getpid())
        with self.assertRaises(ValueError):
            process_detail(99999999)


if __name__ == "__main__":
    unittest.main()
