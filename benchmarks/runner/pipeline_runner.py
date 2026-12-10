import time
from datetime import datetime

from common import (
    BASE_URL,
    parse_args,
    resolve_server_binary,
    validate_wrk,
    start_server,
    wait_for_server,
    stop_server,
    run_wrk,
    parse_wrk,
    get_git_commit,
    append_csv,
)

# ---------------- CONFIG ----------------

DURATION = "30s"
BETWEEN_RUNS_SECONDS = 2

ROUTES = [
    ("controller_static", "/runtime/controller/static"),
    ("controller_di_singleton", "/runtime/controller/request-id"),
    ("controller_single_param", "/runtime/users/123"),
    ("controller_multiple_params", "/runtime/users/asaf/posts/42"),
    ("controller_int_constraint", "/runtime/users/birth-year/2008"),
    ("controller_precedence_static", "/runtime/controller/precedence/me"),
    ("controller_precedence_param", "/runtime/controller/precedence/asaf"),
]

TEST_SETS = [
    {
        "name": "baseline",
        "runs": [(16, 100), (16, 100)],
    },
    {
        "name": "concurrency_curve",
        "runs": [
            (16, 50),
            (16, 100),
            (16, 250),
            (16, 500),
            (16, 1000),
        ],
    },
    {
        "name": "thread_scaling",
        "runs": [
            (2, 500),
            (4, 500),
            (8, 500),
            (16, 500),
        ],
    },
    {
        "name": "stress",
        "runs": [(16, 2000)],
    },
]

RESULT_FIELDS = [
    "session_id",
    "timestamp",
    "git_commit",
    "test_set",
    "route_name",
    "path",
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


# ---------------- WRK ----------------


def wrk_command(threads, connections, path):
    return [
        "wrk",
        "-t", str(threads),
        "-c", str(connections),
        "-d", DURATION,
        BASE_URL + path,
    ]


# ---------------- MAIN ----------------


def main():
    args = parse_args("Mach pipeline benchmark")

    validate_wrk()

    server_bin = resolve_server_binary(
        args.build_dir,
        "PipelineBenchmarks",
    )

    output_file = (
        args.output_dir / "pipeline_wrk_results.csv"
    )

    commit = get_git_commit()
    session_id = datetime.now().strftime("%Y%m%d_%H%M%S")

    total_runs = len(ROUTES) * sum(
        len(test["runs"]) for test in TEST_SETS
    )

    print("Mach pipeline benchmark")
    print(f"Session ID:    {session_id}")
    print(f"Git commit:    {commit}")
    print(f"Duration:      {DURATION}")
    print(f"Server binary: {server_bin}")
    print(f"Routes:        {len(ROUTES)}")
    print(f"Test sets:     {len(TEST_SETS)}")
    print(f"Total runs:    {total_runs}")

    for route_name, path in ROUTES:
        for test in TEST_SETS:
            print()
            print("=" * 72)
            print(
                f"ROUTE: {route_name} ({path}), "
                f"TEST SET: {test['name']}"
            )
            print("=" * 72)

            for run_number, (threads, connections) in enumerate(
                test["runs"],
                start=1,
            ):
                print()
                print(
                    f"[INFO] Run {run_number}/{len(test['runs'])}: "
                    f"t={threads}, "
                    f"c={connections}, "
                    f"d={DURATION}"
                )

                server = start_server(server_bin)

                try:
                    wait_for_server(server)

                    output = run_wrk(
                        wrk_command(
                            threads,
                            connections,
                            path,
                        )
                    )

                    if server.poll() is not None:
                        raise RuntimeError(
                            f"Benchmark server exited with code "
                            f"{server.returncode}"
                        )

                    parsed = parse_wrk(output)

                    append_csv(output_file, RESULT_FIELDS, {
                        "session_id": session_id,
                        "timestamp": datetime.now().isoformat(
                            timespec="seconds"
                        ),
                        "git_commit": commit,
                        "test_set": test["name"],
                        "route_name": route_name,
                        "path": path,
                        "run": run_number,
                        "threads": threads,
                        "connections": connections,
                        "duration": DURATION,
                        **parsed,
                    })

                    print(
                        f"[RESULT] "
                        f"{route_name} {test['name']} "
                        f"t={threads}, "
                        f"c={connections}, "
                        f"rps={parsed['rps']:.2f}, "
                        f"avg={parsed['avg_latency_us']:.2f}us, "
                        f"max={parsed['max_latency_us']:.2f}us, "
                        f"socket_errors={parsed['socket_errors']}, "
                        f"non_2xx_3xx={parsed['non_2xx_3xx']}"
                    )

                finally:
                    stop_server(server)
                    time.sleep(BETWEEN_RUNS_SECONDS)

    print(f"\n[INFO] Results written to: {output_file}")


if __name__ == "__main__":
    main()
