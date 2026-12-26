# Asio strand overhead experiment

Tracking issue: [#171](https://github.com/machframework/mach/issues/171)  
Parent: [#163 — per-thread io_context runtime](https://github.com/machframework/mach/issues/163)

## Objective

Validate in Mach whether removing the additional per-connection Asio strand improves performance when each worker `io_context` is run by exactly one worker thread.

The corresponding `mach-lab` experiment reported an approximately 20% throughput improvement for the no-extra-strand configuration. This is a hypothesis to validate in Mach, not an expected or guaranteed result.

## Comparison

- **Current:** accepted socket dispatched using `net::make_strand(worker_ioc)`.
- **Candidate:** accepted socket dispatched using `worker_ioc.get_executor()`.

Change no other runtime behavior between variants. Preserve worker assignment, socket/session executor association, and the one-thread-per-worker invariant.

## Validation plan

- Trace accept, socket handoff, session construction, and executor ownership.
- Verify all serialization assumptions and identify any operation that depends on strand guarantees.
- Cover concurrent requests, session lifecycle, cancellation, and graceful shutdown.
- Benchmark both variants with identical hardware, build settings, worker count, connection count, and workload.
- Record repeated-run throughput, p50/p95/p99 latency, CPU utilization, memory use, and environment metadata.
- Run relevant tests and ThreadSanitizer where practical.

Do not retain the optimization unless correctness is established and the performance result is reproducible.
