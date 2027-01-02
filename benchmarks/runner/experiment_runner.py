import argparse
import re
import statistics
import time
from pathlib import Path
from datetime import datetime

from common import (
    BASE_URL,
    DEFAULT_BUILD_DIR,
    DEFAULT_OUTPUT_DIR,
    append_csv,
    get_git_commit,
    parse_wrk,
    resolve_server_binary,
    run_wrk,
    start_server,
    stop_server,
    validate_wrk,
    wait_for_server,
)


# ---------------- CONFIG ----------------

DEFAULT_SERVER = "FrameworkBenchmarks"
DEFAULT_PATH = "/plaintext"
DEFAULT_THREADS = 16
DEFAULT_CONNECTIONS = 100
DEFAULT_WARMUP_DURATION = "5s"
DEFAULT_MEASURED_DURATION = "30s"
DEFAULT_RUNS = 5
DEFAULT_COOLDOWN_SECONDS = 3


RESULT_FIELDS = [
    "session_id",
    "timestamp",
    "git_commit",
    "server",
    "path",
    "phase",
    "run",
    "threads",
    "connections",
    "duration",
    "rps",
    "avg_latency_us",
    "latency_stdev_us",
    "max_latency_us",
    "p50_latency_us",
    "p75_latency_us",
    "p90_latency_us",
    "p99_latency_us",
    "requests",
    "transfer_per_sec",
    "socket_errors",
    "non_2xx_3xx",
]


SUMMARY_FIELDS = [
    "session_id",
    "timestamp",
    "git_commit",
    "server",
    "path",
    "runs",
    "threads",
    "connections",
    "duration",
    "median_rps",
    "min_rps",
    "max_rps",
    "median_avg_latency_us",
    "median_p50_latency_us",
    "median_p90_latency_us",
    "median_p99_latency_us",
    "total_socket_errors",
    "total_non_2xx_3xx",
]


# ---------------- ARGUMENTS ----------------


def positive_int(value):
    number = int(value)

    if number <= 0:
        raise argparse.ArgumentTypeError("must be greater than zero")

    return number


def non_negative_int(value):
    number = int(value)

    if number < 0:
        raise argparse.ArgumentTypeError("must not be negative")

    return number


def duration(value):
    if not re.fullmatch(r"[1-9][0-9]*(?:s|m|h)", value):
        raise argparse.ArgumentTypeError(
            "duration must be a positive integer followed by s, m, or h"
        )

    return value


def parse_args():
    parser = argparse.ArgumentParser(
        description="Run a focused, repeatable Mach HTTP benchmark."
    )

    parser.add_argument(
        "--server",
        default=DEFAULT_SERVER,
        help=f"Benchmark server executable (default: {DEFAULT_SERVER})",
    )
    parser.add_argument(
        "--path",
        default=DEFAULT_PATH,
        help=f"HTTP path to benchmark (default: {DEFAULT_PATH})",
    )
    parser.add_argument(
        "--threads",
        type=positive_int,
        default=DEFAULT_THREADS,
        help=f"wrk thread count (default: {DEFAULT_THREADS})",
    )
    parser.add_argument(
        "--connections",
        type=positive_int,
        default=DEFAULT_CONNECTIONS,
        help=f"wrk connection count (default: {DEFAULT_CONNECTIONS})",
    )
    parser.add_argument(
        "--duration",
        type=duration,
        default=DEFAULT_MEASURED_DURATION,
        help=f"Duration of each measured run (default: {DEFAULT_MEASURED_DURATION})",
    )
    parser.add_argument(
        "--runs",
        type=positive_int,
        default=DEFAULT_RUNS,
        help=f"Number of measured runs (default: {DEFAULT_RUNS})",
    )
    parser.add_argument(
        "--warmup-duration",
        type=duration,
        default=DEFAULT_WARMUP_DURATION,
        help=f"Warmup duration before measurements (default: {DEFAULT_WARMUP_DURATION})",
    )
    parser.add_argument(
        "--cooldown",
        type=non_negative_int,
        default=DEFAULT_COOLDOWN_SECONDS,
        help=f"Seconds between measured runs (default: {DEFAULT_COOLDOWN_SECONDS})",
    )
    parser.add_argument(
        "--build-dir",
        type=lambda value: Path(value).resolve(),
        default=DEFAULT_BUILD_DIR,
        help="CMake build directory containing benchmark executables",
    )
    parser.add_argument(
        "--output-dir",
        type=lambda value: __import__("pathlib").Path(value).resolve(),
        default=DEFAULT_OUTPUT_DIR,
        help="Directory for benchmark results",
    )

    args = parser.parse_args()

    if not args.path.startswith("/") or any(char.isspace() for char in args.path):
        parser.error("--path must start with '/' and must not contain whitespace")

    return args


# ---------------- WRK ----------------


def wrk_command(args, run_duration, *, latency=True):
    command = [
        "wrk",
        "-t", str(args.threads),
        "-c", str(args.connections),
        "-d", run_duration,
    ]

    if latency:
        command.append("--latency")

    command.append(BASE_URL + args.path)

    return command


# ---------------- RESULTS ----------------


def median_present(rows, key):
    values = [row[key] for row in rows if row[key] is not None]
    return statistics.median(values) if values else None


def write_summary(args, results, session_id, commit, summary_path):
    rps_values = [row["rps"] for row in results]

    append_csv(summary_path, SUMMARY_FIELDS, {
        "session_id": session_id,
        "timestamp": datetime.now().isoformat(timespec="seconds"),
        "git_commit": commit,
        "server": args.server,
        "path": args.path,
        "runs": len(results),
        "threads": args.threads,
        "connections": args.connections,
        "duration": args.duration,
        "median_rps": statistics.median(rps_values),
        "min_rps": min(rps_values),
        "max_rps": max(rps_values),
        "median_avg_latency_us": median_present(
            results, "avg_latency_us"
        ),
        "median_p50_latency_us": median_present(
            results, "p50_latency_us"
        ),
        "median_p90_latency_us": median_present(
            results, "p90_latency_us"
        ),
        "median_p99_latency_us": median_present(
            results, "p99_latency_us"
        ),
        "total_socket_errors": sum(
            row["socket_errors"] for row in results
        ),
        "total_non_2xx_3xx": sum(
            row["non_2xx_3xx"] for row in results
        ),
    })


# ---------------- BENCHMARK ----------------


def run_benchmark(args):
    validate_wrk()

    server_bin = resolve_server_binary(args.build_dir, args.server)
    results_path = args.output_dir / "experiment_wrk_results.csv"
    summary_path = args.output_dir / "experiment_wrk_summary.csv"

    commit = get_git_commit()
    session_id = datetime.now().strftime("%Y%m%d_%H%M%S")

    print("Mach experiment benchmark")
    print(f"Session ID:       {session_id}")
    print(f"Git commit:       {commit}")
    print(f"Server binary:    {server_bin}")
    print(f"Target:           {BASE_URL}{args.path}")
    print(f"Threads:          {args.threads}")
    print(f"Connections:      {args.connections}")
    print(f"Warmup:           {args.warmup_duration}")
    print(f"Measured runs:    {args.runs}")
    print(f"Measured duration:{args.duration}")
    print(f"Cooldown:         {args.cooldown}s")

    server = start_server(server_bin)
    measured = []

    try:
        wait_for_server(server)

        print(f"\n[INFO] Warmup: {args.warmup_duration}")
        run_wrk(
            wrk_command(args, args.warmup_duration, latency=False),
            print_output=False,
        )

        if server.poll() is not None:
            raise RuntimeError(
                f"Benchmark server exited during warmup with code {server.returncode}"
            )

        for run_number in range(1, args.runs + 1):
            print(f"\n[INFO] Measured run {run_number}/{args.runs}")

            output = run_wrk(
                wrk_command(args, args.duration),
            )

            if server.poll() is not None:
                raise RuntimeError(
                    f"Benchmark server exited with code {server.returncode}"
                )

            parsed = parse_wrk(output)
            row = {
                "session_id": session_id,
                "timestamp": datetime.now().isoformat(timespec="seconds"),
                "git_commit": commit,
                "server": args.server,
                "path": args.path,
                "phase": "measured",
                "run": run_number,
                "threads": args.threads,
                "connections": args.connections,
                "duration": args.duration,
                **parsed,
            }

            append_csv(results_path, RESULT_FIELDS, row)
            measured.append(parsed)

            print(
                f"[RESULT] run={run_number} "
                f"rps={parsed['rps']:.2f}, "
                f"avg={parsed['avg_latency_us']:.2f}us, "
                f"p99={parsed['p99_latency_us']}us, "
                f"socket_errors={parsed['socket_errors']}, "
                f"non_2xx_3xx={parsed['non_2xx_3xx']}"
            )

            if run_number != args.runs and args.cooldown:
                time.sleep(args.cooldown)

    finally:
        stop_server(server)

    write_summary(args, measured, session_id, commit, summary_path)

    rps_values = [row["rps"] for row in measured]
    print(
        f"\n[SUMMARY] median={statistics.median(rps_values):.2f} req/s, "
        f"range={min(rps_values):.2f}-{max(rps_values):.2f}"
    )
    print(f"[INFO] Raw results: {results_path}")
    print(f"[INFO] Summary:     {summary_path}")


def main():
    args = parse_args()
    run_benchmark(args)


if __name__ == "__main__":
    main()
