import statistics
import time
from datetime import datetime

from common import (
    BASE_URL, SCRIPTS_DIR, parse_args, resolve_server_binary,
    validate_wrk, start_server, wait_for_server, stop_server,
    run_wrk, parse_wrk, get_git_commit, append_csv,
)


# ---------------- CONFIG ----------------

THREADS = 16
CONNECTIONS = 100

WARMUP_DURATION = "5s"
MEASURED_DURATION = "30s"
MEASURED_RUNS = 5

BETWEEN_RUNS_SECONDS = 3
BETWEEN_BENCHMARKS_SECONDS = 2

POST_SCRIPT = SCRIPTS_DIR / "post.lua"

BENCHMARKS = [
    {
        "name": "plaintext",
        "method": "GET",
        "path": "/plaintext",
    },
    {
        "name": "json",
        "method": "GET",
        "path": "/json",
    },
    {
        "name": "routing",
        "method": "GET",
        "path": "/users/42",
    },
    {
        "name": "model_binding",
        "method": "POST",
        "path": "/users",
    },
    {
        "name": "minimal_api",
        "method": "POST",
        "path": "/minimal/users/42",
    },
    {
        "name": "controller",
        "method": "POST",
        "path": "/controller/users/42/direct",
    },
    {
        "name": "controller_di",
        "method": "POST",
        "path": "/controller/users/42/service",
    },
]

# Stability tests run by default; use --skip-stability to omit them.
STABILITY_DURATION = "10m"
STABILITY_BENCHMARKS = [
    "plaintext",
    "minimal_api",
    "controller_di",
]

# ---------------- WRK ----------------

def wrk_command(benchmark, duration, latency=True):
    cmd = [
        "wrk",
        "-t", str(THREADS),
        "-c", str(CONNECTIONS),
        "-d", duration,
    ]

    if latency:
        cmd.append("--latency")

    if benchmark["method"] == "POST":
        cmd.extend(["-s", str(POST_SCRIPT)])

    cmd.append(BASE_URL + benchmark["path"])
    return cmd


# ---------------- RESULTS ----------------


RESULT_FIELDS = [
    "session_id",
    "timestamp",
    "git_commit",
    "benchmark",
    "method",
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
    "benchmark",
    "method",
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


def median_present(rows, key):
    values = [row[key] for row in rows if row[key] is not None]
    return statistics.median(values) if values else None


def write_summary(all_results, session_id, commit, summary_path):
    timestamp = datetime.now().isoformat(timespec="seconds")

    for benchmark in BENCHMARKS:
        rows = all_results[benchmark["name"]]
        rps_values = [row["rps"] for row in rows]

        append_csv(summary_path, SUMMARY_FIELDS, {
            "session_id": session_id,
            "timestamp": timestamp,
            "git_commit": commit,
            "benchmark": benchmark["name"],
            "method": benchmark["method"],
            "path": benchmark["path"],
            "runs": len(rows),
            "threads": THREADS,
            "connections": CONNECTIONS,
            "duration": MEASURED_DURATION,
            "median_rps": statistics.median(rps_values),
            "min_rps": min(rps_values),
            "max_rps": max(rps_values),
            "median_avg_latency_us": median_present(
                rows, "avg_latency_us"
            ),
            "median_p50_latency_us": median_present(
                rows, "p50_latency_us"
            ),
            "median_p90_latency_us": median_present(
                rows, "p90_latency_us"
            ),
            "median_p99_latency_us": median_present(
                rows, "p99_latency_us"
            ),
            "total_socket_errors": sum(
                row["socket_errors"] for row in rows
            ),
            "total_non_2xx_3xx": sum(
                row["non_2xx_3xx"] for row in rows
            ),
        })


# ---------------- PERFORMANCE RUNNER ----------------


def run_benchmark(benchmark, commit, session_id, server_bin, csv_path):
    print()
    print("=" * 72)
    print(
        f"BENCHMARK: {benchmark['name']} "
        f"({benchmark['method']} {benchmark['path']})"
    )
    print("=" * 72)

    server = start_server(server_bin)
    measured = []

    try:
        wait_for_server(server)

        print(
            f"[INFO] Warmup: {WARMUP_DURATION} "
            f"for {benchmark['name']}"
        )
        run_wrk(
            wrk_command(benchmark, WARMUP_DURATION, latency=False),
            print_output=False,
        )

        for run_number in range(1, MEASURED_RUNS + 1):
            print(
                f"\n[INFO] Measured run "
                f"{run_number}/{MEASURED_RUNS}"
            )

            output = run_wrk(
                wrk_command(benchmark, MEASURED_DURATION),
            )
            if server.poll() is not None:
                raise RuntimeError(f"Benchmark server exited: {server.returncode}")
            parsed = parse_wrk(output)

            row = {
                "session_id": session_id,
                "timestamp": datetime.now().isoformat(timespec="seconds"),
                "git_commit": commit,
                "benchmark": benchmark["name"],
                "method": benchmark["method"],
                "path": benchmark["path"],
                "phase": "measured",
                "run": run_number,
                "threads": THREADS,
                "connections": CONNECTIONS,
                "duration": MEASURED_DURATION,
                **parsed,
            }

            append_csv(csv_path, RESULT_FIELDS, row)
            measured.append(parsed)

            print(
                f"[RESULT] run={run_number} "
                f"rps={parsed['rps']:.2f}, "
                f"avg={parsed['avg_latency_us']:.2f}us, "
                f"p99={parsed['p99_latency_us']}us, "
                f"errors={parsed['socket_errors'] + parsed['non_2xx_3xx']}"
            )

            if run_number != MEASURED_RUNS:
                time.sleep(BETWEEN_RUNS_SECONDS)

    finally:
        stop_server(server)

    rps_values = [row["rps"] for row in measured]

    print(
        f"\n[SUMMARY] {benchmark['name']}: "
        f"median={statistics.median(rps_values):.2f} req/s, "
        f"range={min(rps_values):.2f}-{max(rps_values):.2f}"
    )

    return measured


# ---------------- STABILITY ----------------


def run_stability_test(benchmark, commit, session_id, server_bin, csv_path):
    print()
    print("=" * 72)
    print(
        f"STABILITY: {benchmark['name']} "
        f"({benchmark['method']} {benchmark['path']})"
    )
    print("=" * 72)

    server = start_server(server_bin)

    try:
        wait_for_server(server)

        print(f"[INFO] Warmup: {WARMUP_DURATION}")
        run_wrk(
            wrk_command(benchmark, WARMUP_DURATION, latency=False),
            print_output=False,
        )

        output = run_wrk(
            wrk_command(benchmark, STABILITY_DURATION),
        )
        if server.poll() is not None:
            raise RuntimeError(f"Benchmark server exited: {server.returncode}")
        parsed = parse_wrk(output)

        append_csv(csv_path, RESULT_FIELDS, {
            "session_id": session_id,
            "timestamp": datetime.now().isoformat(timespec="seconds"),
            "git_commit": commit,
            "benchmark": benchmark["name"],
            "method": benchmark["method"],
            "path": benchmark["path"],
            "phase": "stability",
            "run": 1,
            "threads": THREADS,
            "connections": CONNECTIONS,
            "duration": STABILITY_DURATION,
            **parsed,
        })

        print(
            f"[STABILITY RESULT] "
            f"rps={parsed['rps']:.2f}, "
            f"avg={parsed['avg_latency_us']:.2f}us, "
            f"p99={parsed['p99_latency_us']}us, "
            f"socket_errors={parsed['socket_errors']}, "
            f"non_2xx_3xx={parsed['non_2xx_3xx']}"
        )

    finally:
        stop_server(server)


# ---------------- MAIN ----------------


def main():
    args = parse_args("Mach framework benchmark", allow_skip_stability=True)
    validate_wrk()
    server_bin = resolve_server_binary(args.build_dir, "FrameworkBenchmarks")
    csv_path = args.output_dir / "framework_wrk_results.csv"
    summary_path = args.output_dir / "framework_wrk_summary.csv"

    if not POST_SCRIPT.is_file():
        raise FileNotFoundError(
            f"wrk POST script not found: {POST_SCRIPT}"
        )

    commit = get_git_commit()
    session_id = datetime.now().strftime("%Y%m%d_%H%M%S")

    print("Mach framework benchmark")
    print(f"Session ID:       {session_id}")
    print(f"Git commit:       {commit}")
    print(f"Threads:          {THREADS}")
    print(f"Connections:      {CONNECTIONS}")
    print(f"Warmup:           {WARMUP_DURATION}")
    print(f"Measured runs:    {MEASURED_RUNS}")
    print(f"Measured duration:{MEASURED_DURATION}")
    print(f"Server binary:    {server_bin}")

    all_results = {}

    for index, benchmark in enumerate(BENCHMARKS):
        all_results[benchmark["name"]] = run_benchmark(
            benchmark,
            commit,
            session_id,
            server_bin,
            csv_path,
        )

        if index != len(BENCHMARKS) - 1:
            time.sleep(BETWEEN_BENCHMARKS_SECONDS)

    write_summary(all_results, session_id, commit, summary_path)

    print(f"\n[INFO] Raw results: {csv_path}")
    print(f"[INFO] Summary:     {summary_path}")

    if not args.skip_stability:
        selected = {
            benchmark["name"]: benchmark
            for benchmark in BENCHMARKS
        }

        for name in STABILITY_BENCHMARKS:
            time.sleep(BETWEEN_BENCHMARKS_SECONDS)
            run_stability_test(selected[name], commit, session_id, server_bin, csv_path)


if __name__ == "__main__":
    main()
