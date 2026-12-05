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

SCRIPTS = SCRIPTS_DIR / "binding"

THREADS = 16
CONNECTIONS = 100
DURATION = "30s"

BENCHMARKS = [
    ("baseline", "/benchmark/baseline", "wrk-baseline.lua"),
    ("small", "/benchmark/binding/small", "wrk-small.lua"),
    ("large", "/benchmark/binding/large", "wrk-large.lua"),
    ("malformed", "/benchmark/binding/failure", "wrk-malformed.lua"),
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


def wrk_command(route, script):
    return [
        "wrk",
        "-t", str(THREADS),
        "-c", str(CONNECTIONS),
        "-d", DURATION,
        "-s", str(script),
        BASE_URL + route,
    ]


# ---------------- MAIN ----------------


def main():
    args = parse_args("Mach binding benchmark")

    validate_wrk()

    server_bin = resolve_server_binary(
        args.build_dir,
        "BindingPerformanceBenchmark",
    )

    output_file = args.output_dir / "binding.csv"

    for _, _, script_name in BENCHMARKS:
        script = SCRIPTS / script_name

        if not script.is_file():
            raise FileNotFoundError(
                f"wrk script not found: {script}"
            )

    commit = get_git_commit()
    session_id = datetime.now().strftime("%Y%m%d_%H%M%S")

    print("Mach binding benchmark")
    print(f"Session ID:    {session_id}")
    print(f"Git commit:    {commit}")
    print(f"Threads:       {THREADS}")
    print(f"Connections:   {CONNECTIONS}")
    print(f"Duration:      {DURATION}")
    print(f"Server binary: {server_bin}")

    server = start_server(server_bin)

    try:
        wait_for_server(server)

        for name, route, script_name in BENCHMARKS:
            print()
            print("=" * 72)
            print(f"BENCHMARK: {name} ({route})")
            print("=" * 72)

            output = run_wrk(
                wrk_command(route, SCRIPTS / script_name),
                cwd=SCRIPTS,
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
                "benchmark": name,
                "path": route,
                "threads": THREADS,
                "connections": CONNECTIONS,
                "duration": DURATION,
                **parsed,
            })

            print(
                f"[RESULT] "
                f"rps={parsed['rps']:.2f}, "
                f"avg={parsed['avg_latency_us']:.2f}us, "
                f"socket_errors={parsed['socket_errors']}, "
                f"non_2xx_3xx={parsed['non_2xx_3xx']}"
            )

    finally:
        stop_server(server)

    print(f"\n[INFO] Results written to: {output_file}")


if __name__ == "__main__":
    main()
