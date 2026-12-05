import time
from datetime import datetime

from common import (
    BASE_URL,
    SCRIPTS_DIR,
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

SCRIPTS = SCRIPTS_DIR / "request"

DURATION = "30s"
BETWEEN_RUNS_SECONDS = 2

TEST_CONFIGS = [
    (1, 1),
    (2, 10),
    (4, 25),
    (8, 50),
    (16, 100),
    (16, 250),
    (16, 500),
]

BENCHMARKS = [
    {
        "name": "plain",
        "route": "/benchmark/request/plain",
    },
    {
        "name": "headers",
        "route": "/benchmark/request/headers",
        "headers": [
            "X-Test-1: value-1",
            "X-Test-2: value-2",
            "User-Agent: MachBenchmark/1.0",
            "Accept: */*",
            "Accept-Encoding: identity",
        ],
    },
    {
        "name": "cookies",
        "route": "/benchmark/request/cookies",
        "headers": [
            "Cookie: session=abcdef123456; theme=dark; locale=en-US; tracking=xyz789",
        ],
    },
    {
        "name": "body",
        "route": "/benchmark/request/body",
        "script": "wrk-body.lua",
    },
    {
        "name": "binding_small",
        "route": "/benchmark/request/binding/small",
        "script": "wrk-small.lua",
    },
    {
        "name": "binding_large",
        "route": "/benchmark/request/binding/large",
        "script": "wrk-large.lua",
    },
]

RESULT_FIELDS = [
    "session_id",
    "timestamp",
    "git_commit",
    "benchmark",
    "path",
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


def wrk_command(benchmark, threads, connections):
    cmd = [
        "wrk",
        "-t", str(threads),
        "-c", str(connections),
        "-d", DURATION,
    ]

    for header in benchmark.get("headers", []):
        cmd.extend(["-H", header])

    script_name = benchmark.get("script")

    if script_name:
        cmd.extend([
            "-s",
            str(SCRIPTS / script_name),
        ])

    cmd.append(BASE_URL + benchmark["route"])

    return cmd


# ---------------- MAIN ----------------


def main():
    args = parse_args("Mach request benchmark")

    validate_wrk()

    server_bin = resolve_server_binary(
        args.build_dir,
        "RequestBenchmarks",
    )

    output_file = (
        args.output_dir / "request_wrk_results.csv"
    )

    for benchmark in BENCHMARKS:
        script_name = benchmark.get("script")

        if script_name:
            script = SCRIPTS / script_name

            if not script.is_file():
                raise FileNotFoundError(
                    f"wrk script not found: {script}"
                )

    commit = get_git_commit()
    session_id = datetime.now().strftime("%Y%m%d_%H%M%S")

    print("Mach request benchmark")
    print(f"Session ID:    {session_id}")
    print(f"Git commit:    {commit}")
    print(f"Duration:      {DURATION}")
    print(f"Server binary: {server_bin}")
    print(f"Benchmarks:    {len(BENCHMARKS)}")
    print(f"Test configs:  {len(TEST_CONFIGS)}")
    print(f"Total runs:    {len(BENCHMARKS) * len(TEST_CONFIGS)}")

    server = start_server(server_bin)

    try:
        wait_for_server(server)

        for benchmark in BENCHMARKS:
            print()
            print("=" * 72)
            print(
                f"BENCHMARK: {benchmark['name']} "
                f"({benchmark['route']})"
            )
            print("=" * 72)

            for threads, connections in TEST_CONFIGS:
                print()
                print(
                    f"[INFO] Running benchmark: "
                    f"t={threads}, "
                    f"c={connections}, "
                    f"d={DURATION}"
                )

                output = run_wrk(
                    wrk_command(
                        benchmark,
                        threads,
                        connections,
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
                    "benchmark": benchmark["name"],
                    "path": benchmark["route"],
                    "threads": threads,
                    "connections": connections,
                    "duration": DURATION,
                    **parsed,
                })

                print(
                    f"[RESULT] "
                    f"{benchmark['name']} "
                    f"t={threads}, "
                    f"c={connections}, "
                    f"rps={parsed['rps']:.2f}, "
                    f"avg={parsed['avg_latency_us']:.2f}us, "
                    f"max={parsed['max_latency_us']:.2f}us, "
                    f"socket_errors={parsed['socket_errors']}, "
                    f"non_2xx_3xx={parsed['non_2xx_3xx']}"
                )

                time.sleep(BETWEEN_RUNS_SECONDS)

    finally:
        stop_server(server)

    print(f"\n[INFO] Results written to: {output_file}")


if __name__ == "__main__":
    main()
