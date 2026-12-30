import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools.report import parse_events, summarize


def event(window, *, alert=False, calibrating=False, feature=8):
    return {"window": window, "feature": feature, "baseline": 8,
            "enter_threshold": 24, "clear_threshold": 16,
            "calibrating": calibrating, "alert": alert}


def from_records(*records):
    return parse_events(json.dumps(record) for record in records)


class ReportTests(unittest.TestCase):
    def test_recovery_incident(self):
        result = summarize(from_records(event(1, calibrating=True),
            event(2, alert=True, feature=40), event(3, alert=True, feature=50), event(4)))
        self.assertEqual(result["observed_windows"], 4)
        self.assertEqual(result["calibration_windows"], 1)
        self.assertEqual(result["alert_windows"], 2)
        self.assertEqual(result["incidents"], [{"start_window": 2, "end_window": 3,
            "observed_alert_windows": 2, "peak_feature": 50, "end_reason": "recovered"}])

    def test_gap_breaks_incident(self):
        result = summarize(from_records(event(5, alert=True), event(8, alert=True)))
        self.assertEqual(result["missing_windows"], 2)
        self.assertEqual([r["end_reason"] for r in result["incidents"]],
                         ["telemetry_gap", "stream_ended"])

    def test_invalid_records(self):
        with self.assertRaisesRegex(ValueError, "line 1"):
            list(parse_events(["invalid"]))
        with self.assertRaisesRegex(ValueError, "increase strictly"):
            list(from_records(event(2), event(2)))
        with self.assertRaisesRegex(ValueError, "cannot be in alert"):
            list(from_records(event(1, calibrating=True, alert=True)))
        with self.assertRaisesRegex(ValueError, "nonnegative integer"):
            list(from_records(event(1, feature=True)))

    def test_empty(self):
        result = summarize([])
        self.assertIsNone(result["mean_feature"])
        self.assertEqual(result["incidents"], [])

    def test_cli(self):
        script = Path(__file__).resolve().parents[1] / "tools" / "report.py"
        with tempfile.TemporaryDirectory() as folder:
            path, output = Path(folder) / "data.jsonl", Path(folder) / "summary.json"
            path.write_text(json.dumps(event(1)) + "\n")
            result = subprocess.run([sys.executable, str(script), str(path), "--output", str(output)],
                                    capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(json.loads(output.read_text())["observed_windows"], 1)
            bad = subprocess.run([sys.executable, str(script), str(path), "--output", str(path)],
                                 capture_output=True, text=True)
            self.assertEqual(bad.returncode, 2)


if __name__ == "__main__":
    unittest.main()
