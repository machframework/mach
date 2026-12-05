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

BETWEEN_PHASES_SECONDS = 5
BETWEEN_SERVERS_SECONDS = 2

ROUTES = [
    ("controller_static", "/runtime/controller/static"),
    ("controller_di_singleton", "/runtime/controller/request-id"),
    ("controller_multiple_params", "/runtime/users/asaf/posts/42"),
]

TEST_SETS = [
    {
        "name": "endurance_10m_500",
        "reuse_server": False,
        "runs": [
            (16, 500, "10m", "steady"),
        ],
    },
    {
        "name": "endurance_10m_1000",
        "reuse_server": False,
        "runs": [
            (16, 1000, "10m", "steady"),
        ],
    },
    {
        "name": "recovery_spike",
        "reuse_server": True,
        "runs": [
            (16, 2000, "2m", "spike_1"),
            (16, 100, "2m", "recovery_1"),
            (16, 2000, "2m", "spike_2"),
            (16, 100, "2m", "recovery_2"),
        ],
    },
]

RESULT_FIELDS = [
    "session_id",
    "timestamp",
    "git_commit",
    "test_set",
    "phase",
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


def wrk_command(threads, connections, duration, path):
    return [
        "wrk",
        "-t", str(threads),
        "-c", str(connections),
        "-d", duration,
        BASE_URL + path,
    ]


# ---------------- RUNNERS ----------------


def run_phase(
    server,
    output_file,
    session_id,
    commit,
    route_name,
    path,
    test_name,
    run_number,
    threads,
    connections,
    duration,
    phase,
):
    print()
    print(
        f"[INFO] Phase: {phase}, "
        f"t={threads}, "
        f"c={connections}, "
        f"d={duration}"
    )

    output = run_wrk(
        wrk_command(
            threads,
            connections,
            duration,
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
        "test_set": test_name,
        "phase": phase,
        "route_name": route_name,
        "path": path,
        "run": run_number,
        "threads": threads,
        "connections": connections,
        "duration": duration,
        **parsed,
    })

    print(
        f"[RESULT] "
        f"{route_name} {test_name}/{phase} "
        f"t={threads}, "
        f"c={connections}, "
        f"d={duration}, "
        f"rps={parsed['rps']:.2f}, "
        f"avg={parsed['avg_latency_us']:.2f}us, "
        f"max={parsed['max_latency_us']:.2f}us, "
        f"socket_errors={parsed['socket_errors']}, "
        f"non_2xx_3xx={parsed['non_2xx_3xx']}"
    )


def run_single_server_test(
    server_bin,
    output_file,
    session_id,
    commit,
    route_name,
    path,
    test,
):
    server = start_server(server_bin)

    try:
        wait_for_server(server)

        for run_number, config in enumerate(
            test["runs"],
            start=1,
        ):
            threads, connections, duration, phase = config

            run_phase(
                server,
                output_file,
                session_id,
                commit,
                route_name,
                path,
                test["name"],
                run_number,
                threads,
                connections,
                duration,
                phase,
            )

            time.sleep(BETWEEN_PHASES_SECONDS)

    finally:
        stop_server(server)
        time.sleep(BETWEEN_SERVERS_SECONDS)


def run_fresh_server_test(
    server_bin,
    output_file,
    session_id,
    commit,
    route_name,
    path,
    test,
):
    for run_number, config in enumerate(
        test["runs"],
        start=1,
    ):
        threads, connections, duration, phase = config

        server = start_server(server_bin)

        try:
            wait_for_server(server)

            run_phase(
                server,
                output_file,
                session_id,
                commit,
                route_name,
                path,
                test["name"],
                run_number,
                threads,
                connections,
                duration,
                phase,
            )

        finally:
            stop_server(server)
            time.sleep(BETWEEN_SERVERS_SECONDS)


# ---------------- MAIN ----------------


def main():
    args = parse_args("Mach pipeline stability benchmark")

    validate_wrk()

    server_bin = resolve_server_binary(
        args.build_dir,
        "PipelineBenchmarks",
    )

    output_file = (
        args.output_dir / "pipeline_stability_wrk_results.csv"
    )

    commit = get_git_commit()
    session_id = datetime.now().strftime("%Y%m%d_%H%M%S")

    total_runs = len(ROUTES) * sum(
        len(test["runs"]) for test in TEST_SETS
    )

    print("Mach pipeline stability benchmark")
    print(f"Session ID:    {session_id}")
    print(f"Git commit:    {commit}")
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
            print(
                f"Server reuse: {test['reuse_server']}"
            )
            print("=" * 72)

            runner = (
                run_single_server_test
                if test["reuse_server"]
                else run_fresh_server_test
            )

            runner(
                server_bin,
                output_file,
                session_id,
                commit,
                route_name,
                path,
                test,
            )

    print(f"\n[INFO] Results written to: {output_file}")


if __name__ == "__main__":
    main()
