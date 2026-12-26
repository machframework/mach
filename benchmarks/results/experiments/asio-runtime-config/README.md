# Asio Runtime Configuration Experiments

## Purpose
Evaluate whether tuning Boost.Asio runtime configuration can improve Mach's server throughput and latency.

## Methodology
Benchmark the same seven HTTP workloads using `wrk`, with:
- 16 threads and 100 connections.
- 5 measured runs of 30 seconds per workload.
- 5-second warmup per workload.
- Additional 10-minute stability tests for selected workloads.

## Experiments
- `baseline-pre`: initial baseline measurements, collected across two sessions.
- `baseline-post`: clean baseline after the initial experiments.
- `preallocated_io_objects_32`: test of preallocating 32 I/O objects.
- `task_usec_10`: test of setting `scheduler.task_usec = 10`.

## Results
Compared with `baseline-post`:

| Variant | Throughput result |
|---|---|
| Preallocated I/O objects (32) | Mostly unchanged: -0.4% to +2.2% |
| `scheduler.task_usec = 10` | Lower in all workloads: -0.8% to -7.4% |

All measured workloads reported zero socket errors and zero non-2xx/3xx responses. The 32-object preallocation variant showed no substantial overall improvement; the `task_usec = 10` variant performed worse.

Raw measurements and summaries are retained in `results/`.
