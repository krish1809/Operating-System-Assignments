import unittest
from processpulse.scheduler import (ALGORITHMS, compare_all, fair_share, predicted_shares,
                                    simulate, simulated_shares, weight_for_nice)

JOBS = [{"pid": "P1", "arrival": 0, "burst": 5}, {"pid": "P2", "arrival": 1, "burst": 3},
        {"pid": "P3", "arrival": 2, "burst": 1}]
# Classic textbook workload (burst 24/3/3, all at t=0): FCFS average waiting time is 17.
TEXTBOOK = [{"pid": "P1", "arrival": 0, "burst": 24}, {"pid": "P2", "arrival": 0, "burst": 3},
            {"pid": "P3", "arrival": 0, "burst": 3}]


class SchedulerTests(unittest.TestCase):
    def test_all_algorithms_complete_all_processes(self):
        for name in ALGORITHMS:
            result = simulate(name, JOBS, quantum=2)
            self.assertEqual(len(result["processes"]), 3, name)
            self.assertTrue(all(p["turnaround"] >= p["burst"] for p in result["processes"]), name)
            busy = sum(s["end"] - s["start"] for s in result["timeline"] if s["pid"] != "IDLE")
            self.assertEqual(busy, 9, name)          # total work is conserved

    def test_round_robin_quantum_validation(self):
        with self.assertRaises(ValueError):
            simulate("Round Robin", JOBS, quantum=0)

    def test_invalid_burst(self):
        with self.assertRaises(ValueError):
            simulate("FCFS", [{"pid": "P1", "burst": 0}])

    def test_invalid_nice(self):
        with self.assertRaises(ValueError):
            simulate("Fair (CFS-style)", [{"pid": "P1", "burst": 3, "nice": 25}])

    def test_textbook_fcfs_and_sjf_waiting_times(self):
        self.assertEqual(simulate("FCFS", TEXTBOOK)["averages"]["waiting"], 17.0)
        self.assertEqual(simulate("SJF", TEXTBOOK)["averages"]["waiting"], 3.0)

    def test_srtf_never_worse_than_sjf_on_waiting(self):
        jobs = [{"pid": "A", "arrival": 0, "burst": 8}, {"pid": "B", "arrival": 1, "burst": 4},
                {"pid": "C", "arrival": 2, "burst": 9}, {"pid": "D", "arrival": 3, "burst": 5}]
        self.assertLessEqual(simulate("SRTF", jobs)["averages"]["waiting"],
                             simulate("SJF", jobs)["averages"]["waiting"])

    def test_idle_gap_is_reported(self):
        r = simulate("FCFS", [{"pid": "A", "arrival": 3, "burst": 2}])
        self.assertEqual(r["timeline"][0]["pid"], "IDLE")
        self.assertLess(r["cpu_utilization"], 100)

    def test_compare_all_ranks_sjf_best_on_waiting_for_textbook_case(self):
        c = compare_all(TEXTBOOK, quantum=4)
        self.assertEqual(len(c["summary"]), len(ALGORITHMS))
        self.assertIn(c["best"]["waiting"], ("SJF", "SRTF"))


class FairShareTests(unittest.TestCase):
    def test_weight_table_matches_kernel_anchor_points(self):
        self.assertEqual(weight_for_nice(0), 1024)
        self.assertEqual(weight_for_nice(10), 110)
        self.assertEqual(weight_for_nice(-20), 88761)
        self.assertEqual(weight_for_nice(19), 15)

    def test_predicted_shares_sum_to_100(self):
        self.assertAlmostEqual(sum(predicted_shares([0, 5, 10])), 100, delta=0.05)

    def test_fair_share_matches_weight_formula(self):
        sim = simulated_shares([0, 5, 10], "Fair (CFS-style)", ticks=2000)
        for got, want in zip(sim, predicted_shares([0, 5, 10])):
            self.assertAlmostEqual(got, want, delta=0.6)

    def test_round_robin_ignores_nice(self):
        sim = simulated_shares([0, 5, 10], "Round Robin", ticks=2000)
        self.assertLess(max(sim) - min(sim), 1.0)

    def test_equal_nice_gives_equal_shares(self):
        sim = simulated_shares([0, 0], "Fair (CFS-style)", ticks=1000)
        self.assertAlmostEqual(sim[0], sim[1], delta=0.2)

    def test_late_arrival_does_not_monopolise_cpu(self):
        r = fair_share([{"pid": "old", "arrival": 0, "burst": 200},
                        {"pid": "new", "arrival": 100, "burst": 200}])
        window = [s for s in r["timeline"] if 100 <= s["start"] < 140 and s["pid"] == "old"]
        self.assertTrue(window, "the old task must still run right after the newcomer arrives")


if __name__ == "__main__":
    unittest.main()
