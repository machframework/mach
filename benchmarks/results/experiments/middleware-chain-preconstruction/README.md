# Middleware Pipeline Preconstruction Experiment

## Purpose

Evaluate whether constructing Mach's middleware execution chain once, when the `Dispatcher` is created, reduces per-request overhead compared with rebuilding the chain for every request.

The experiment also evaluates a follow-up optimization: capturing the already-constructed downstream continuation by reference instead of copying it when creating `mach::Next`.

## What Is Being Tested

Three implementations were compared:

1. **Baseline** — constructs the nested middleware continuation chain inside the request-dispatch path.
2. **Preconstructed pipeline** — `MiddlewarePipeline::build()` constructs the chain once. `Dispatcher` retains the resulting `InternalNext` and invokes it for each request.
3. **Preconstructed pipeline with reference capture** — retains the preconstructed chain and changes the `mach::Next` callback to capture the downstream `InternalNext` by reference (`&next`) rather than copying it (`next = next`).

The third variation combines both optimizations. **This is the implementation included in Mach and selected for adoption.**

### Tested Commits

| Configuration | Commit |
|---|---|
| Baseline | `4a51e9d8d70af45e666e22dd8f299c1ec1b5639c` |
| Preconstructed pipeline | `b1bd7a3d20a411d80ef47cd3500f83ddb5f5901a` |
| Preconstructed pipeline with reference capture | `76ee8b3924fe9f8fa8eace1951539278891748a7` |

## Methodology

Benchmarks were run with `wrk` against the Mach `FrameworkBenchmarks` server.

- Threads: 16
- Connections: 100
- Focused plaintext benchmark: 5 measured runs of 30 seconds
- Full endpoint benchmark: 5 measured runs of 30 seconds per endpoint
- Full endpoint suite: seven HTTP scenarios
- Stability validation: 10 minutes each for plaintext, minimal API, and controller DI

The focused plaintext benchmark was run once for the baseline and preconstructed pipeline, and twice for the reference-capture implementation. The first reference-capture run was notably lower than the repeat run. Both sessions are retained to show the observed variability.

## Results

### Focused Plaintext Benchmark

Median throughput from each five-run session:

| Configuration | Commit | Median throughput (req/s) | Range (req/s) |
|---|---|---:|---:|
| Baseline | `4a51e9d` | 531,212 | 515,088–536,969 |
| Preconstructed pipeline | `b1bd7a3` | 541,903 | 529,535–546,598 |
| Preconstructed pipeline + reference capture (first run) | `76ee8b3` | 509,183 | 502,227–527,467 |
| Preconstructed pipeline + reference capture (repeat run) | `76ee8b3` | 543,543 | 525,603–552,985 |

The preconstructed-pipeline run was approximately **2.0% faster** than the baseline by median throughput. The reference-capture repeat was approximately **2.3% faster** than the baseline, while its first run was approximately **4.1% slower**.

The variation between the two reference-capture sessions demonstrates meaningful run-to-run variability. These focused measurements do not independently establish the performance benefit of reference capture.

### Full Endpoint Benchmark

The full endpoint suite was run for both preconstructed implementations. The table compares their median throughput:

| Scenario | Method and path | Preconstructed pipeline (req/s) | With reference capture (req/s) | Difference |
|---|---|---:|---:|---:|
| Plaintext | `GET /plaintext` | 528,626 | 548,662 | +3.8% |
| JSON | `GET /json` | 491,274 | 512,577 | +4.3% |
| Routing | `GET /users/42` | 483,128 | 501,471 | +3.8% |
| Model binding | `POST /users` | 422,659 | 436,180 | +3.2% |
| Minimal API | `POST /minimal/users/42` | 413,516 | 418,903 | +1.3% |
| Controller | `POST /controller/users/42/direct` | 401,503 | 402,716 | +0.3% |
| Controller DI | `POST /controller/users/42/service` | 401,545 | 405,108 | +0.9% |

All seven endpoint medians were higher in the reference-capture session. However, these were separate benchmark sessions, not interleaved or paired measurements. The differences should therefore be treated as observed results rather than proof that reference capture caused the gains.

The retained results do not include a corresponding full endpoint suite for the baseline implementation. Consequently, this table does not claim a direct full-suite comparison against the baseline.

### Stability Validation

Each preconstructed implementation was also tested for 10 minutes on plaintext, minimal API, and controller DI:

| Scenario | Preconstructed pipeline (req/s) | With reference capture (req/s) |
|---|---:|---:|
| Plaintext | 542,821 | 553,807 |
| Minimal API | 414,329 | 421,388 |
| Controller DI | 402,965 | 406,961 |

All six stability runs completed with zero reported socket errors and zero non-2xx/3xx responses.

### Correctness and Lifetime Considerations

The full test suite passed: **260 tests passed** on the tested implementation.

The preconstructed chain is owned by `Dispatcher`, and the middleware pipeline remains alive for the lifetime of that chain. The reference-capture variation relies on the downstream continuation remaining part of this persistent chain.

Reference capture is appropriate for the current synchronous middleware invocation model. A future asynchronous middleware design must explicitly establish the lifetime of per-request execution state and any continuation retained beyond the invocation.

## Conclusion

Preconstructing the middleware execution chain removes its per-request construction overhead and showed a modest improvement in the focused plaintext comparison against the baseline.

The adopted implementation includes an additional reference-capture optimization. This avoids copying the downstream continuation when constructing `mach::Next`.

The reference-capture implementation produced higher median throughput across all seven full-suite endpoint comparisons and all three stability scenarios. However, the focused plaintext measurements varied substantially between sessions, and the benchmark sessions were not interleaved. The available results therefore support adopting the combined implementation, but do not conclusively quantify the independent performance contribution of reference capture.

All retained benchmark sessions reported zero socket errors and zero non-2xx/3xx responses.

## Measurement Limitations

The CSV files retain throughput, average latency, latency percentiles (p50/p75/p90/p99 in raw results), and socket/HTTP error counts.

CPU utilization, memory usage, and machine/toolchain environment metadata were not collected for this experiment.

Benchmark sessions were run sequentially rather than in an interleaved control/experiment order. System and run-to-run variation may therefore contribute to the observed differences. The results should be interpreted as measurements from these sessions, not as a controlled estimate of causal performance impact.

Raw measurements and summaries are retained in `results/`:

- `baseline/` — focused plaintext baseline results.
- `preconstructed_pipeline/` — focused plaintext and full endpoint results for the preconstructed implementation.
- `preconstructed_pipeline_ref_capture/` — focused plaintext, full endpoint, and stability results for the reference-capture implementation included in Mach.
