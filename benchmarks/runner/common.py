import argparse
import csv
import os
import re
import shutil
import socket
import subprocess
import time
from pathlib import Path


# ---------------- PATHS ----------------

ROOT = Path(__file__).resolve().parents[2]
BENCHMARKS_DIR = ROOT / "benchmarks"
SCRIPTS_DIR = BENCHMARKS_DIR / "scripts"

DEFAULT_OUTPUT_DIR = BENCHMARKS_DIR / "results" / "local"
DEFAULT_BUILD_DIR = ROOT / "build"


# ---------------- SERVER CONFIGURATION ----------------

SERVER_HOST = "127.0.0.1"
SERVER_PORT = 3143
BASE_URL = f"http://{SERVER_HOST}:{SERVER_PORT}"


# ---------------- COMMAND-LINE ARGUMENTS ----------------

def parse_args(description, *, allow_skip_stability=False):
    parser = argparse.ArgumentParser(description=description)

    parser.add_argument(
        "--output-dir",
        type=Path,
        default=DEFAULT_OUTPUT_DIR,
        help="Directory for benchmark results",
    )

    parser.add_argument(
        "--build-dir",
        type=Path,
        default=DEFAULT_BUILD_DIR,
        help="CMake build directory containing benchmark executables",
    )

    if allow_skip_stability:
        parser.add_argument(
            "--skip-stability",
            action="store_true",
            help="Skip the long-running stability tests",
        )

    args = parser.parse_args()

    args.output_dir = args.output_dir.resolve()
    args.build_dir = args.build_dir.resolve()

    return args


# ---------------- EXECUTABLE VALIDATION ----------------

def resolve_server_binary(build_dir, name):
    if os.name == "nt":
        name += ".exe"

    path = build_dir / "benchmarks" / name

    if not path.is_file():
        raise FileNotFoundError(
            f"Benchmark executable not found: {path}"
        )

    if not os.access(path, os.X_OK):
        raise PermissionError(
            f"Benchmark executable is not executable: {path}"
        )

    return path


def validate_wrk():
    if shutil.which("wrk") is None:
        raise RuntimeError(
            "wrk was not found in PATH. "
            "Install wrk before running benchmarks."
        )


# ---------------- SERVER CONTROL ----------------

def start_server(server_bin):
    try:
        with socket.create_connection(
            (SERVER_HOST, SERVER_PORT),
            timeout=0.1,
        ):
            pass
    except ConnectionRefusedError:
        pass
    else:
        raise RuntimeError(
            f"Port {SERVER_PORT} is already accepting connections"
        )

    print(f"[INFO] Starting benchmark server: {server_bin}")

    return subprocess.Popen(
        [str(server_bin)],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )


def wait_for_server(proc, timeout=10):
    print("[INFO] Waiting for server...")

    deadline = time.monotonic() + timeout

    while time.monotonic() < deadline:
        if proc.poll() is not None:
            raise RuntimeError(
                f"Benchmark server exited early "
                f"with code {proc.returncode}"
            )

        try:
            with socket.create_connection(
                (SERVER_HOST, SERVER_PORT),
                timeout=0.1,
            ):
                if proc.poll() is not None:
                    raise RuntimeError(
                        "Benchmark server exited during startup"
                    )

                print("[INFO] Server is ready.")
                return

        except OSError:
            time.sleep(0.1)

    raise RuntimeError(
        "Benchmark server did not become ready"
    )


def stop_server(proc, timeout=5):
    if proc.poll() is not None:
        return

    print("[INFO] Stopping benchmark server...")

    try:
        proc.terminate()
        proc.wait(timeout=timeout)

    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait()


# ---------------- WRK EXECUTION ----------------

def run_wrk(cmd, *, cwd=None, print_output=True):
    print("[INFO] Running:", " ".join(cmd))

    result = subprocess.run(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        cwd=cwd,
    )

    if print_output:
        print(result.stdout)

    if result.returncode != 0:
        raise RuntimeError(
            f"wrk failed with exit code {result.returncode}:\n"
            f"{result.stdout}"
        )

    return result.stdout


# ---------------- METRIC CONVERSION ----------------

def metric_to_float(value):
    match = re.fullmatch(
        r"([0-9.]+)([kKmMgG]?)",
        value,
    )

    if not match:
        raise ValueError(
            f"Invalid metric format: {value}"
        )

    number = float(match.group(1))
    suffix = match.group(2).lower()

    multipliers = {
        "": 1.0,
        "k": 1_000.0,
        "m": 1_000_000.0,
        "g": 1_000_000_000.0,
    }

    return number * multipliers[suffix]


def latency_to_us(value):
    match = re.fullmatch(
        r"([0-9.]+)(ns|us|ms|s)",
        value,
    )

    if not match:
        raise ValueError(
            f"Invalid latency format: {value}"
        )

    number = float(match.group(1))
    unit = match.group(2)

    multipliers = {
        "ns": 0.001,
        "us": 1.0,
        "ms": 1_000.0,
        "s": 1_000_000.0,
    }

    return number * multipliers[unit]


# ---------------- WRK PARSING ----------------

def parse_wrk(output):
    metrics = {
        "rps": None,
        "avg_latency_us": None,
        "latency_stdev_us": None,
        "max_latency_us": None,
        "p50_latency_us": None,
        "p75_latency_us": None,
        "p90_latency_us": None,
        "p99_latency_us": None,
        "requests": None,
        "transfer_per_sec": None,
        "socket_errors": 0,
        "non_2xx_3xx": 0,
    }

    percentile_re = re.compile(
        r"^(50|75|90|99)%\s+"
        r"([0-9.]+(?:ns|us|ms|s))$"
    )

    for raw_line in output.splitlines():
        line = raw_line.strip()

        if line.startswith("Requests/sec:"):
            metrics["rps"] = metric_to_float(
                line.split()[-1]
            )

        elif line.startswith("Transfer/sec:"):
            metrics["transfer_per_sec"] = line.split()[-1]

        elif line.startswith("Latency "):
            parts = line.split()

            if len(parts) >= 4:
                metrics["avg_latency_us"] = latency_to_us(
                    parts[1]
                )

                metrics["latency_stdev_us"] = latency_to_us(
                    parts[2]
                )

                metrics["max_latency_us"] = latency_to_us(
                    parts[3]
                )

        elif "requests in" in line:
            match = re.search(
                r"(\d+)\s+requests in",
                line,
            )

            if match:
                metrics["requests"] = int(match.group(1))

        elif line.startswith("Socket errors:"):
            metrics["socket_errors"] = sum(
                int(value)
                for value in re.findall(
                    r"(?:connect|read|write|timeout)\s+(\d+)",
                    line,
                )
            )

        elif line.startswith("Non-2xx or 3xx responses:"):
            metrics["non_2xx_3xx"] = int(
                line.split(":")[-1].strip()
            )

        else:
            match = percentile_re.fullmatch(line)

            if match:
                percentile = match.group(1)

                metrics[f"p{percentile}_latency_us"] = (
                    latency_to_us(match.group(2))
                )

    required = (
        "rps",
        "avg_latency_us",
        "max_latency_us",
        "requests",
    )

    if any(metrics[key] is None for key in required):
        raise RuntimeError(
            f"Failed to parse wrk output:\n{output}"
        )

    return metrics


# ---------------- GIT METADATA ----------------

def get_git_commit():
    try:
        return subprocess.check_output(
            ["git", "rev-parse", "HEAD"],
            cwd=ROOT,
            text=True,
            stderr=subprocess.DEVNULL,
        ).strip()

    except (OSError, subprocess.CalledProcessError):
        return "unknown"


# ---------------- CSV OUTPUT ----------------

def append_csv(path, fieldnames, row):
    path.parent.mkdir(
        parents=True,
        exist_ok=True,
    )

    has_content = (
        path.exists()
        and path.stat().st_size > 0
    )

    if has_content:
        with path.open("r", newline="", encoding="utf-8") as file:
            header = next(csv.reader(file), None)

        if header != list(fieldnames):
            raise RuntimeError(
                f"Incompatible CSV schema: {path}"
            )

    with path.open("a", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(
            file,
            fieldnames=fieldnames,
        )

        if not has_content:
            writer.writeheader()

        writer.writerow(row)
