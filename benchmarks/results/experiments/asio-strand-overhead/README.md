# Asio Strand Overhead Experiment

## Purpose

Determine whether creating a separate Boost.Asio strand for every accepted connection introduces measurable overhead in Mach's server.

## What is being tested

Replace the per-connection strand executor:

`net::make_strand(worker_ioc)`

with the worker's existing executor:

`worker_ioc.get_executor()`

Each worker `io_context` is serviced by exactly one worker thread, potentially making the additional per-connection strand redundant. The acceptor's own strand remains unchanged.

## Methodology

Compare the original implementation against the modified implementation using seven HTTP benchmark scenarios.

- Benchmark tool: `wrk`
- Threads: 16
- Connections: 100
- 5-second warmup per scenario
- 5 measured runs of 30 seconds per scenario
- One initial experimental run and one repeat run

## Results

Median throughput improvement compared with the baseline, using the repeat experimental run:

| Scenario | Baseline (req/s) | No-strand (req/s) | Improvement |
|---|---:|---:|---:|
| Plaintext | 453,141 | 543,348 | +19.9% |
| JSON | 409,769 | 499,860 | +22.0% |
| Routing | 425,682 | 487,759 | +14.6% |
| Model binding | 379,756 | 423,803 | +11.6% |
| Minimal API | 364,506 | 404,151 | +10.9% |
| Controller | 359,045 | 396,833 | +10.5% |
| Controller DI | 354,362 | 403,649 | +13.9% |

All seven scenarios improved in both experimental runs. The repeat run reproduced the direction and scale of the initial gains. All measured runs reported zero socket errors and zero non-2xx/3xx responses.

## Correctness and stability validation

- Full test suite: 260 tests passed.
- Added regression coverage for eight concurrent client connections sharing a single worker.
- Existing multi-worker concurrency and server lifecycle tests passed.
- A stability run exercised plaintext, minimal API, and controller DI for 10 minutes each. All three completed with zero reported socket errors and zero non-2xx/3xx responses.

Shutdown while a request is actively in flight is not specifically covered by a dedicated test. The existing lifecycle tests should not be interpreted as proving that scenario.

## Measurement limitations

The retained CSVs include throughput, average latency, p50/p75/p90/p99 latency, and socket/HTTP error counts. They do not include p95 latency, CPU utilization, memory usage, or machine/toolchain environment metadata. Those metrics were not collected for this experiment.

Raw measurements and summaries are retained in `results/`.
