# Asio Strand Overhead Experiment

## Purpose
Determine whether creating a separate Boost.Asio strand for every accepted connection introduces measurable overhead in Mach's server.

## What is being tested
Replace the per-connection strand executor:

`net::make_strand(worker_ioc)`

with the worker's existing executor:

`worker_ioc.get_executor()`

Each worker `io_context` is serviced by exactly one worker thread, potentially making the additional per-connection strand redundant.

## Methodology
Compare the original implementation against the modified implementation using seven HTTP benchmark scenarios.

- Benchmark tool: `wrk`
- Threads: 16
- Connections: 100
- 5 measured runs of 30 seconds per scenario
- 5-second warmup per scenario

## Results
Median throughput improvement compared with baseline:

| Scenario | Improvement |
|---|---:|
| Plaintext | +20.2% |
| JSON | +21.7% |
| Routing | +14.4% |
| Model binding | +11.8% |
| Minimal API | +13.0% |
| Controller | +13.2% |
| Controller DI | +13.5% |

All seven scenarios improved, with lower median average latency. Both benchmark runs reported zero socket errors and zero non-2xx/3xx responses.

The results are promising, but correctness, concurrency and shutdown behavior still require validation before considering the change production-ready.

Raw measurements and summaries are retained in `results/`.
