import unittest
from processpulse.deadlock import request_check, safety_check
from processpulse.memory import belady_sweep, simulate_pages

BELADY = [1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5]
CLASSIC_A = [[0, 1, 0], [2, 0, 0], [3, 0, 2], [2, 1, 1], [0, 0, 2]]
CLASSIC_M = [[7, 5, 3], [3, 2, 2], [9, 0, 2], [2, 2, 2], [4, 3, 3]]


class MemoryTests(unittest.TestCase):
    def test_known_lru_example(self):
        self.assertEqual(simulate_pages([7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2], 3, "LRU")["faults"], 9)

    def test_textbook_fifo_and_optimal(self):
        s = [7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1]
        self.assertEqual(simulate_pages(s, 3, "FIFO")["faults"], 15)
        self.assertEqual(simulate_pages(s, 3, "Optimal")["faults"], 9)
        self.assertEqual(simulate_pages(s, 3, "LRU")["faults"], 12)

    def test_invalid_frames(self):
        with self.assertRaises(ValueError):
            simulate_pages([1, 2], 0)

    def test_unknown_algorithm(self):
        with self.assertRaises(ValueError):
            simulate_pages([1, 2], 2, "MRU")

    def test_optimal_is_lower_bound(self):
        for frames in (2, 3, 4):
            opt = simulate_pages(BELADY, frames, "Optimal")["faults"]
            for algo in ("FIFO", "LRU", "Clock"):
                self.assertLessEqual(opt, simulate_pages(BELADY, frames, algo)["faults"])

    def test_clock_hand_computed_example(self):
        self.assertEqual(simulate_pages(BELADY, 3, "Clock")["faults"], 9)

    def test_enough_frames_means_only_compulsory_faults(self):
        for algo in ("FIFO", "LRU", "Optimal", "Clock"):
            self.assertEqual(simulate_pages(BELADY, 5, algo)["faults"], 5, algo)

    def test_beladys_anomaly_for_fifo_only_among_stack_algorithms(self):
        r = belady_sweep(BELADY, 6)
        self.assertEqual(r["series"]["FIFO"][2:4], [9, 10])           # 3 frames -> 9, 4 frames -> 10
        self.assertTrue(any(a["algorithm"] == "FIFO" for a in r["anomalies"]))
        self.assertFalse(any(a["algorithm"] in ("LRU", "Optimal") for a in r["anomalies"]))


class DeadlockTests(unittest.TestCase):
    def test_classic_safe_state(self):
        r = safety_check(CLASSIC_A, CLASSIC_M, [3, 3, 2])
        self.assertTrue(r["safe"])
        self.assertEqual(r["safe_sequence"], ["P1", "P3", "P4", "P0", "P2"])

    def test_unsafe_state_has_no_sequence(self):
        # Two processes each hold one unit and need one more; nothing is free.
        r = safety_check([[1], [1]], [[2], [2]], [0])
        self.assertFalse(r["safe"])
        self.assertEqual(r["unfinished"], ["P0", "P1"])

    def test_request_granted_when_state_stays_safe(self):
        self.assertEqual(request_check(CLASSIC_A, CLASSIC_M, [3, 3, 2], 1, [1, 0, 2])["decision"], "GRANT")

    def test_request_denied_when_it_would_be_unsafe(self):
        # Textbook: after P1's grant (available 2,3,0), P0 asking (0,2,0) leads to an unsafe state.
        alloc = [row[:] for row in CLASSIC_A]; alloc[1] = [3, 0, 2]
        self.assertEqual(request_check(alloc, CLASSIC_M, [2, 3, 0], 0, [0, 2, 0])["decision"], "DENY")

    def test_request_waits_when_resources_not_free(self):
        self.assertEqual(request_check(CLASSIC_A, CLASSIC_M, [3, 3, 2], 0, [0, 0, 3])["decision"], "WAIT")

    def test_request_above_claim_is_error(self):
        self.assertEqual(request_check(CLASSIC_A, CLASSIC_M, [3, 3, 2], 1, [9, 0, 0])["decision"], "ERROR")


if __name__ == "__main__":
    unittest.main()
