#!/usr/bin/env python3
"""Run independent Cardputer simulator worlds until death or a frame limit."""

import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]


def positive_int(value):
    number = int(value)
    if number < 1:
        raise argparse.ArgumentTypeError("must be positive")
    return number


def summarize_telemetry(log_path, end_ms):
    decisions = []
    path_plans = []
    event_counts = Counter()
    death = None
    with log_path.open(encoding="utf-8") as log:
        for line in log:
            record = json.loads(line)
            kind = record.get("type")
            event_counts[kind] += 1
            if kind == "decision":
                decisions.append(record)
            elif kind == "path_plan":
                path_plans.append(record)
            elif kind == "death" and death is None:
                death = record

    time_by_decision = defaultdict(lambda: {"transitions": 0, "duration_ms": 0})
    for index, decision in enumerate(decisions):
        next_ms = decisions[index + 1].get("ms", end_ms) if index + 1 < len(decisions) else end_ms
        duration_ms = max(0, int(next_ms) - int(decision.get("ms", 0)))
        key = (
            decision.get("hero_index", "unknown"),
            decision.get("goal", "unknown"),
            decision.get("reason", "unknown"),
            decision.get("preferred_skill", "unknown"),
            decision.get("journey", "unknown"),
            decision.get("selection_rule", "unknown"),
            decision.get("target_kind", "none"),
        )
        totals = time_by_decision[key]
        totals["transitions"] += 1
        totals["duration_ms"] += duration_ms

    decisions_by_context = [
        {
            "hero_index": key[0],
            "goal": key[1],
            "reason": key[2],
            "preferred_skill": key[3],
            "journey": key[4],
            "selection_rule": key[5],
            "target_kind": key[6],
            **totals,
        }
        for key, totals in time_by_decision.items()
    ]
    decisions_by_context.sort(key=lambda item: (-item["duration_ms"], item["goal"], item["reason"]))

    unreachable_reasons = Counter(
        plan.get("failure_reason", "unknown") for plan in path_plans if not plan.get("reachable", False)
    )
    return {
        "death": death,
        "decision_summary": {
            "transitions": len(decisions),
            "time_by_decision": decisions_by_context,
            "path_plans": {
                "total": len(path_plans),
                "reachable": sum(bool(plan.get("reachable")) for plan in path_plans),
                "unreachable": sum(not bool(plan.get("reachable")) for plan in path_plans),
                "unreachable_reasons": dict(sorted(unreachable_reasons.items())),
                "failures": event_counts["path_failure"],
                "stuck": event_counts["stuck"],
                "recoveries": event_counts["path_recovery"],
            },
        },
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="new directory for the batch and its logs")
    parser.add_argument("--runs", type=positive_int, default=50)
    parser.add_argument("--frames", type=positive_int, default=10000,
                        help="maximum simulator frames per run")
    parser.add_argument("--speed", type=positive_int, default=96, choices=range(1, 129),
                        metavar="1-128")
    parser.add_argument("--seed", type=int, default=1, help="first seed; subsequent runs increment it")
    args = parser.parse_args()
    if args.seed < 0 or args.seed + args.runs - 1 > 0xffffffff:
        parser.error("seed range must fit in an unsigned 32-bit integer")

    args.output.mkdir(parents=True, exist_ok=False)
    binary = args.output.resolve() / "sim_device"
    subprocess.run(["g++", "-std=c++17", "-O2", str(ROOT / "tools/simulator/device.cpp"),
                    "-o", str(binary)], check=True)
    summary = {"requested_runs": args.runs, "frame_limit": args.frames,
               "speed": args.speed, "runs": []}
    summary_path = args.output / "summary.json"
    for index in range(args.runs):
        seed = args.seed + index
        run_dir = args.output / f"run-{index + 1:04d}"
        run_dir.mkdir()
        result = subprocess.run(
            [str(binary), str(run_dir), str(run_dir / "preferences.bin"),
             "--headless-frames", str(args.frames), "--seed", str(seed),
             "--sd-dir", str(run_dir / "sd"), "--stop-on-death"],
            input=f"SPEED {args.speed}\n", text=True, capture_output=True,
        )
        (run_dir / "simulator.log").write_text(result.stdout + result.stderr, encoding="utf-8")
        result.check_returncode()
        done = next((line for line in result.stdout.splitlines() if line.startswith("SIM_DONE ")), None)
        if done is None:
            raise RuntimeError(f"run {index + 1} did not report its stop reason")
        fields = dict(field.split("=", 1) for field in done.split()[1:])
        if fields.get("reason") not in ("death", "frame_limit"):
            raise RuntimeError(f"run {index + 1} stopped unexpectedly: {done}")
        log_path = run_dir / "telemetry.jsonl"
        telemetry = summarize_telemetry(log_path, int(fields["game_ms"])) if log_path.exists() else {
            "death": None,
            "decision_summary": {
                "transitions": 0, "time_by_decision": [],
                "path_plans": {"total": 0, "reachable": 0, "unreachable": 0,
                               "unreachable_reasons": {}, "failures": 0, "stuck": 0, "recoveries": 0},
            },
        }
        summary["runs"].append({"run": index + 1, "seed": seed,
                                "frames": int(fields["frames"]),
                                "game_ms": int(fields["game_ms"]),
                                "reason": fields["reason"], **telemetry})
        temporary = summary_path.with_suffix(".tmp")
        temporary.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
        temporary.replace(summary_path)
        print(f"{index + 1}/{args.runs}: seed {seed}, {fields['reason']}, "
              f"{fields['frames']} frames", flush=True)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, RuntimeError, subprocess.SubprocessError, ValueError) as error:
        print(f"Batch failed: {error}", file=sys.stderr)
        sys.exit(1)