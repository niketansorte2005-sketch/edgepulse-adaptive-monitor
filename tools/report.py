"""Summarize EdgePulse JSON-lines telemetry (Python standard library only)."""
import argparse
import json
import sys
from pathlib import Path

INTEGER_FIELDS = ("window", "feature", "baseline", "enter_threshold", "clear_threshold")


def parse_events(lines):
    previous = 0
    for number, raw in enumerate(lines, 1):
        if not raw.strip():
            continue
        try:
            event = json.loads(raw)
            if not isinstance(event, dict):
                raise ValueError("record must be an object")
            for field in INTEGER_FIELDS:
                if type(event.get(field)) is not int or event[field] < 0:
                    raise ValueError(f"{field} must be a nonnegative integer")
            for field in ("calibrating", "alert"):
                if type(event.get(field)) is not bool:
                    raise ValueError(f"{field} must be boolean")
            if event["window"] <= previous:
                raise ValueError("window numbers must increase strictly")
            if event["calibrating"] and event["alert"]:
                raise ValueError("calibrating window cannot be in alert")
            previous = event["window"]
            yield event
        except (ValueError, TypeError) as error:
            raise ValueError(f"line {number}: {error}") from error


def summarize(events):
    count = missing = alert_count = calibration = feature_sum = peak = 0
    previous = None
    current = None
    incidents = []
    for event in events:
        window, feature = event["window"], event["feature"]
        if previous is not None:
            gap = window - previous - 1
            missing += gap
            # Cannot assume an alert remained continuous across missing windows.
            if gap and current is not None:
                current["end_window"] = previous
                current["end_reason"] = "telemetry_gap"
                incidents.append(current)
                current = None
        count += 1
        previous = window
        calibration += int(event["calibrating"])
        feature_sum += feature
        peak = max(peak, feature)
        if event["alert"]:
            alert_count += 1
            if current is None:
                current = {"start_window": window, "observed_alert_windows": 0,
                           "peak_feature": feature}
            current["observed_alert_windows"] += 1
            current["peak_feature"] = max(current["peak_feature"], feature)
        elif current is not None:
            current["end_window"] = window - 1
            current["end_reason"] = "recovered"
            incidents.append(current)
            current = None
    if current is not None:
        current["end_window"] = previous
        current["end_reason"] = "stream_ended"
        incidents.append(current)
    return {"observed_windows": count, "missing_windows": missing,
            "calibration_windows": calibration, "alert_windows": alert_count,
            "mean_feature": round(feature_sum / count, 3) if count else None,
            "peak_feature": peak if count else None, "incidents": incidents}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("telemetry", type=Path, help="JSONL file from firmware or simulator")
    parser.add_argument("--output", type=Path, help="optional JSON report file")
    args = parser.parse_args(argv)
    try:
        if args.output and args.output.resolve() == args.telemetry.resolve():
            raise ValueError("output must not overwrite input telemetry")
        with args.telemetry.open(encoding="utf-8") as lines:
            report = summarize(parse_events(lines))
        output = json.dumps(report, indent=2)
        if args.output:
            args.output.write_text(output + "\n", encoding="utf-8")
        print(output)
        return 0
    except (OSError, ValueError) as error:
        print(f"Telemetry error: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
