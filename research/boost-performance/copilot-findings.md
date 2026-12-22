# Boost.Asio and Boost.Beast performance findings

Research for [machframework/mach#165](https://github.com/machframework/mach/issues/165), supporting [#123](https://github.com/machframework/mach/issues/123). This is an investigation only; no optimization has been implemented or measured here.

## Executive summary

Mach’s server has a single `boost::asio::io_context`, constructed with `AppOptions::threadCount` and run by that many threads. Accepted connections receive their own strand. This is a **multi-threaded, single-context** runtime, not a multi-`io_context` runtime as one phrase in the issue suggests. The existing constructor already gives Asio the worker-count concurrency hint; using an unsafe single-thread hint would contradict the actual runtime.

The strongest Mach-specific candidates to benchmark are:

1. **Avoid an unnecessary executor handoff at session start.** The listener obtains the accepted socket’s executor, then starts the session on the base `io_context`; `BeastSession::run()` immediately dispatches to the socket executor/strand. Starting the coroutine on the saved socket executor may make that dispatch redundant. Preserve per-connection strand serialization and measure connection churn before removing any dispatch.
2. **Measure Beast `http::message_generator`’s type-erasure cost.** Mach returns `string_body` responses on both normal and error paths, while `message_generator` stores its implementation through a `unique_ptr`. A single concrete response type may avoid per-response type-erasure overhead (including its implementation allocation), but should only replace it if the full response path improves.
3. **Compare Boost 1.91 and 1.92, then evaluate selected 1.92 Asio configuration options.** Mach’s benchmark record used 1.91, while CMake’s source fallback is 1.92. The 1.92 Asio history includes scheduler, `io_uring`, and Linux mutex changes. These are configuration- and workload-dependent; none establish an end-to-end Mach gain.

Concrete executor types, buffer/allocator tuning, and socket options are lower-priority measurements. The existing session already reuses one `beast::flat_buffer`; its lifetime is appropriate and it avoids rebuilding the dynamic buffer for each request. Preserve this reuse and the strand while measuring. No additional implementation issue is justified before benchmark evidence exists.

### Verified Mach baseline and applicability

- [`Server.cpp`](https://github.com/machframework/mach/blob/main/src/server/Server.cpp#L19-L29) constructs one `io_context` with `threadCount`; [`Server::run`](https://github.com/machframework/mach/blob/main/src/server/Server.cpp#L39-L95) runs it on the calling thread and `threadCount - 1` worker threads.
- [`BeastListener.cpp`](https://github.com/machframework/mach/blob/main/src/server/BeastListener.cpp#L35-L42) constructs the acceptor on a strand. Each accepted socket is assigned a new strand by [`async_accept`](https://github.com/machframework/mach/blob/main/src/server/BeastListener.cpp#L105-L113).
- The listener reads `socket.get_executor()` but does not use the resulting local; it calls `co_spawn(m_ioc, ...)` instead. `BeastSession::run()` then dispatches to `m_stream.get_executor()` before operating on session state ([listener](https://github.com/machframework/mach/blob/main/src/server/BeastListener.cpp#L115-L139), [session](https://github.com/machframework/mach/blob/main/src/server/BeastSession.cpp#L42-L54)).
- Each session owns and reuses a `beast::flat_buffer` ([`BeastSession.hpp`](https://github.com/machframework/mach/blob/main/src/server/BeastSession.hpp#L38-L43)); each read creates a request parser with Mach’s body/header limits ([`BeastSession.cpp`](https://github.com/machframework/mach/blob/main/src/server/BeastSession.cpp#L57-L67)).
- Mach uses `http::string_body` for inbound requests and adapted responses; the session’s handler and read-error factory return `http::message_generator` ([`BeastSession.hpp`](https://github.com/machframework/mach/blob/main/src/server/BeastSession.hpp#L54-L80), [`BeastResponseAdapter.cpp`](https://github.com/machframework/mach/blob/main/src/adapter/outbound/BeastResponseAdapter.cpp#L9-L37)).
- [`AppOptions`](https://github.com/machframework/mach/blob/main/include/mach/AppOptions.hpp#L20-L31) defaults to four workers, a 30-second request timeout, a 1 MiB request-body limit, a 16 KiB header limit, and an 8 KiB target limit.
- [`Dependencies.cmake`](https://github.com/machframework/mach/blob/main/cmake/Dependencies.cmake#L5-L18) accepts installed Boost 1.91 or later and falls back to 1.92. The checked-in benchmark environment says its measured Boost was 1.91 ([`environment.md`](https://github.com/machframework/mach/blob/main/benchmarks/results/v1.1.0/environment.md#L39-L50)); therefore “Mach on Boost 1.92” is not the measured baseline.
- Mach requires C++20; the contribution guide lists MSVC 19.44+ on Windows and GCC 13.3+ or Clang 17.0.6+ on Linux. Any version-gated Asio 1.92 experiment and concrete-executor prototype should be built with those supported toolchains, not just the Linux benchmark compiler.

## Candidate optimizations

### A. Runtime configuration and Boost releases

#### A1. Benchmark Boost 1.92 against the recorded 1.91 baseline

**Option and evidence.** Boost 1.92 includes Asio 1.38.2. Its [Asio revision history](https://github.com/boostorg/asio/blob/boost-1.92.0/doc/history.qbk#L10) records a configurable `scheduler.assume_continuation`, `io_uring` ring and submission settings, use of Linux futexes for “slim” mutexes, a reactor send/receive path using `MSG_DONTWAIT` where available, and an optimization to `io_context::poll_one()` for a concurrency hint of one. The [runtime configuration reference](https://github.com/boostorg/asio/blob/boost-1.92.0/doc/overview/configuration.qbk) documents these options and their defaults. Asio 1.91 history also records Windows `SRWLOCK` as the default mutex and the addition of a slim mutex implementation ([1.91 history](https://github.com/boostorg/asio/blob/boost-1.92.0/doc/history.qbk#L67)).

**Why it might help / Mach touchpoints.** A library upgrade can improve synchronization or reactor costs without a Mach code change. The 1.92 scheduler option may help applications whose handlers are short-running; changing it would require constructing `m_ioc` with the Asio configuration service, at [`Server.hpp`](https://github.com/machframework/mach/blob/main/src/server/Server.hpp#L36-L48) / [`Server.cpp`](https://github.com/machframework/mach/blob/main/src/server/Server.cpp#L24-L29). The Linux `io_uring` ring-count option could matter only if Mach’s Asio build actually uses the `io_uring` backend. Asio’s history explicitly limits these settings to that backend; its implementation overview explains that `io_uring` is optional for file I/O and using it for all asynchronous operations requires enabling it and disabling epoll ([implementation overview](https://github.com/boostorg/asio/blob/boost-1.92.0/doc/overview/implementation.qbk)).

**Risks and limits.** `assume_continuation=true` may hold posted handlers in a thread-local queue until the current handler finishes. The configuration documentation warns this can delay work another thread might otherwise pick up when a handler runs for a long time. Mach invokes synchronous request handling between asynchronous reads/writes; real user handlers may not be short or predictable. Benchmark the default and candidate setting separately, and do not infer safety or performance from a microbenchmark of trivial handlers. `io_uring` is Linux-only and depends on kernel, liburing, and build configuration; it is not a Windows option. The 1.92 `poll_one()` optimization is not directly relevant to Mach’s server loop, which calls `run()`.

**Benchmark.** First build the same Mach commit with Boost 1.91 and 1.92, leaving application settings unchanged. Then, only on a verified Linux `io_uring` build, compare epoll and `io_uring` as separate backend builds. Compare default versus `assume_continuation` for plain, JSON, and body-binding requests under several workers. A one-worker context defaults to `assume_continuation=true`, so record the effective setting and compare an explicitly disabled setting only as a separate control. Record throughput, p50/p90/p99 latency, CPU per request, and memory. Validate response correctness, timeouts, keep-alive, and shutdown; report build flags, kernel, liburing, and compiler. Run the same 1.91/1.92 comparison on Windows to isolate library changes that apply to IOCP.

#### A2. Keep the concurrency hint truthful; do not use unsafe hints in Mach’s normal server

**Option and evidence.** The one-argument `io_context` constructor accepts a concurrency hint; Asio documents it as a suggestion, not a maximum, and explains that a reactor backend recognizes a hint of one for single-thread optimizations. Its [configuration reference](https://github.com/boostorg/asio/blob/boost-1.92.0/doc/overview/configuration.qbk) says the `UNSAFE` hint disables scheduler and reactor-I/O locking and requires all operations on the context and its I/O objects to occur in only one thread at a time. `UNSAFE_IO` has similarly strict single-thread constraints for I/O.

**Mach applicability and risk.** Mach currently constructs the context with `threadCount`, which matches its number of run threads. A worker-count benchmark can find a workload-specific sweet spot, but that is not evidence that the hint itself should be falsified. Do not define `BOOST_ASIO_CONCURRENCY_HINT_1=...UNSAFE` or disable locking globally: Mach runs multiple threads and has `signal_set`, acceptor, and socket operations. For `threadCount == 1`, compare the normal truthful hint of one against the default only if measuring a documented configuration difference; do not apply it to multi-threaded runs.

**Benchmark.** At fixed 1, 2, 4, and hardware-concurrency worker counts, compare RPS and tail latency under the same concurrent keep-alive workload. Measure CPU utilization and context switches. The context’s actual number of `run()` threads must equal the hint in every tested configuration; include concurrent connection and shutdown stress tests.

#### A3. Measure Asio’s continuation scheduling configuration (Boost 1.92+)

**Option and evidence.** `scheduler.assume_continuation` is disabled by default unless the scheduler concurrency hint is one. When enabled it queues all posted handlers on a fast thread-local queue and flushes them in bulk after the current handler. Asio’s configuration reference describes possible gains for short-running handlers and the delayed-work risk for long handlers ([configuration docs](https://github.com/boostorg/asio/blob/boost-1.92.0/doc/overview/configuration.qbk), [implementation/history](https://github.com/boostorg/asio/blob/boost-1.92.0/doc/history.qbk)).

**Mach applicability and risks.** Mach’s request-dispatch path is synchronous, then each session awaits network I/O. It is not yet established that the hot handlers fit Asio’s short-handler case. The option is available through execution-context configuration during `io_context` construction; this is version-specific and requires a Boost 1.92+ guard if supported alongside 1.91. Long or imbalanced user callbacks may affect tail latency or fairness. This is a controlled experiment, not a recommended default.

**Benchmark.** Compare default and enabled configurations on the same Boost build with worker count and endpoint held constant. For a one-worker context the default is already enabled; compare against an explicit `false` setting only as a diagnostic control. Include a very small no-content route, JSON serialization, and a deliberately CPU-heavier application handler. Measure RPS and p50/p99 latency per endpoint, per-worker CPU, and fairness under mixed short/long requests. Reject a throughput-only win if long-request p99 or starvation worsens.

#### A4. Treat Linux `io_uring` settings as a separate backend experiment

**Option and evidence.** Asio 1.92 adds `reactor.io_uring_ring_count`, `ring_size`, and `submit_batch_size`; the defaults documented are one ring, 16384 entries, and a submission threshold of 128. Multiple rings may improve multi-thread scalability but increase per-ring locked memory. The Asio configuration docs identify them as Linux `io_uring`-backend options. Asio’s implementation overview says `BOOST_ASIO_HAS_IO_URING` alone enables file operations; using `io_uring` for all asynchronous operations also requires disabling epoll ([overview](https://github.com/boostorg/asio/blob/boost-1.92.0/doc/overview/implementation.qbk)).

**Mach applicability and risks.** Mach’s measured baseline uses Boost 1.91 on Ubuntu 24.04 and does not document an `io_uring` build. Its CMake does not select a backend; Asio feature detection and build macros determine the actual backend. This is unavailable on Windows, and kernel/liburing/runtime permissions and locked-memory limits can constrain it. Changing ring count or size trades scalability and operation capacity against memory and should not be done without recording the backend and system limits.

**Benchmark.** On Linux only, use identical server and load-generator configurations across epoll and the verified `io_uring` build. Sweep ring count (1 and worker count) and one or two ring-size / batch-size alternatives at 1, 4, and 16 workers. Measure throughput, tail latency, CPU, RSS/locked memory, and connection errors under both persistent requests and connection churn. Include correctness, cancellation, timeout, and graceful-shutdown tests. Do not compare results across unlike kernels without labeling them.

### B. Executors, dispatch, and coroutine scheduling

#### B1. Spawn the session on its socket strand

**Option and evidence.** Asio’s [strand documentation](https://www.boost.org/doc/libs/1_92_0/doc/html/boost_asio/overview/core/strands.html) describes serialized handler execution as the mechanism for safe access to shared I/O objects. Mach accepts each socket on a newly created strand, saves `socket.get_executor()`, spawns the coroutine on the base context, and then dispatches from `run()` to the stream executor. These are the code paths linked in the baseline above.

**Why it might help.** If `co_spawn` starts the coroutine on the accepted socket’s executor, `run()`’s initial dispatch to that same strand may be an immediate no-op rather than an extra executor transition. The listener already retrieves that executor, making the test particularly localized.

**Risks and limits.** The dispatch is part of the current correctness structure: session stream operations and session state must remain serialized even when many threads call `io_context::run()`. Any change must keep the socket and coroutine on the same strand, and the session alive for all outstanding operations. Do not remove the dispatch unless the coroutine is demonstrably initiated on the identical strand. Asio’s executor behavior and backend costs differ across IOCP and epoll.

**Benchmark.** Compare current behavior with `co_spawn` using the accepted socket executor while keeping the dispatch (first, for a correctness-preserving isolation), then measure whether the dispatch is provably redundant. Focus on many short-lived connections and keep-alive sessions separately; the extra transition occurs once per connection, so a warm persistent-connection benchmark may hide it. Record connections/second, RPS, p50/p99 first-response latency, CPU per accepted connection, and errors. Stress concurrent requests, keep-alive, cancellation, and shutdown on Windows and Linux.

#### B2. Consider reducing type erasure only after profiling

**Option and evidence.** Beast defines `tcp_stream` as `basic_stream<tcp, any_io_executor, ...>` ([Boost 1.92 source](https://github.com/boostorg/beast/blob/boost-1.92.0/include/boost/beast/core/tcp_stream.hpp)); `any_io_executor` is a polymorphic executor abstraction ([Asio reference](https://www.boost.org/doc/libs/1_92_0/doc/html/boost_asio/reference/any_io_executor.html)). Beast’s `http::message_generator` is another type-erasure layer: its constructor uses `boost::make_unique` for the concrete generator implementation ([constructor source](https://github.com/boostorg/beast/blob/boost-1.92.0/include/boost/beast/http/impl/message_generator.hpp)).

**Mach applicability and expected benefit.** `tcp_stream` uses an erased executor even though Mach’s server is internally tied to one `io_context`; executor dispatch and virtual calls may add small costs. More concretely, Mach’s response adapter always constructs `response<string_body>` and error responses are also `string_body`, while the session returns `message_generator`. A non-erased response path could avoid the generator’s implementation indirection and likely its per-message heap allocation. Both are hypotheses about end-to-end impact, not proven bottlenecks.

**Risks and limits.** A concrete stream executor must match the strand assigned at accept and propagate consistently through the socket, Beast stream, awaitable, and `co_spawn`; this increases template coupling to Mach’s private server implementation. `message_generator` lets Beast write multiple concrete message types through one interface, so changing it narrows future flexibility. The current generator’s allocation is not evidence that it is significant relative to string/body, request adaptation, and routing allocations. Keep the existing generalized type unless profiles or allocation counts show a material cost. Executor types and ABI requirements should be checked against every supported compiler and Boost version.

**Benchmark.** Measure each change independently. For executor type, compare cycles/request and connections/second for persistent and churn workloads. For message generation, compare no-content, small text, JSON, and larger responses; report allocations/request and bytes allocated along with RPS, CPU, and p99 latency. Ensure both variants emit identical headers, payloads, keep-alive behavior, and error responses.

### C. Beast buffers and allocation behavior

#### C1. Preserve and profile the reused `flat_buffer`; test bounds cautiously

**Option and evidence.** Beast’s [`basic_flat_buffer`](https://www.boost.org/doc/libs/1_92_0/libs/beast/doc/html/beast/ref/boost__beast__basic_flat_buffer.html) provides a contiguous dynamic buffer, supports a configurable maximum size, and can retain capacity after `clear()`. Mach owns one `flat_buffer` per session and reuses it across sequential `async_read` calls. This is already a useful reuse pattern.

**Potential benefit.** Reserve or a session-appropriate maximum might reduce growth or bound per-connection input memory. Beast also offers static buffers that avoid dynamic allocation in exchange for an inline fixed-size capacity. These could help only if profiles show buffer growth/allocation is material.

**Risks and limits.** The flat buffer holds wire bytes read ahead; it is not the parser’s body string. Setting its limit equal to `maxRequestHeaderSize` would be incorrect because it may also contain body bytes and bytes belonging to the next keep-alive request. Mach permits 1 MiB request bodies. A large inline static buffer multiplies its footprint by every concurrent session; a too-small maximum can fail otherwise valid reads. `reserve()` can shift cost to connection creation and retain memory in idle sessions. Do not infer this buffer’s necessary size from header limits alone.

**Benchmark.** Measure current flat-buffer capacity and allocation counts for small headers, maximum-size headers, small/large bodies, and pipelined or coalesced keep-alive traffic. Compare default, justified reserve values, and any bounded variant only while testing requests at and just below/above configured limits. Track RPS, p99 latency, allocations/connection, and RSS as both active and mostly idle connection counts rise.

#### C2. Evaluate custom allocators or pools only from allocation profiles

**Option and evidence.** Beast’s `basic_flat_buffer` supports an allocator template, and HTTP message fields/body types also expose allocator customization. This enables a per-session or pooled allocation strategy without replacing Asio/Beast I/O algorithms ([flat buffer API](https://www.boost.org/doc/libs/1_92_0/libs/beast/doc/html/beast/ref/boost__beast__basic_flat_buffer.html), [HTTP message reference](https://www.boost.org/doc/libs/1_92_0/libs/beast/doc/html/beast/ref/boost__beast__http__message.html)).

**Mach applicability and risks.** Request parsing uses `string_body`, the request adapter materializes target, headers, cookies, and body into Mach-owned strings/maps, and the response adapter copies the Mach response body into Beast’s string body. Allocator tuning may not help if those conversions dominate. A memory resource must outlive every buffer and message using it, including asynchronous response writes; do not bind response allocations to a request-local resource. Pooling increases ownership complexity, retained memory, and fragmentation risk.

**Benchmark.** First collect sampled allocation counts/bytes and profiles for plain, header-heavy, cookie-heavy, small JSON, and large-body endpoints. If a repeatable hotspot points to Beast fields/buffers, prototype only one allocator scope at a time and measure allocations/request, CPU, p99, and steady-state RSS across low/high concurrency. Include pool exhaustion, exception, cancellation, and connection-close paths.

### D. Networking and accept behavior

#### D1. Test `TCP_NODELAY` for latency-sensitive small responses

**Option and evidence.** Asio’s [`tcp::no_delay`](https://www.boost.org/doc/libs/1_92_0/doc/html/boost_asio/reference/ip__tcp/no_delay.html) controls TCP_NODELAY. Mach currently configures address reuse/exclusivity on the acceptor, but no per-socket `no_delay` setting appears in the listener/session code. The option is per accepted connection.

**Potential benefit and risks.** Disabling Nagle may reduce latency for small writes when data would otherwise be coalesced, at the potential cost of more/smaller packets and CPU or throughput. Beast’s async write and the OS TCP stack may already produce favorable write patterns; a lower latency result is not guaranteed. The socket option is supported on Windows and Linux but packetization and defaults are OS-dependent.

**Benchmark.** Compare enabled/disabled on small no-content/text and JSON responses, with persistent and newly opened connections. Use both same-host and network-separated load generation if possible. Report p50/p99 latency, RPS, CPU, packet rate/bytes, and retransmissions. Also include larger responses to detect throughput regressions.

#### D2. Do not tune listen backlog or kernel socket buffers without a matching workload

**Option and evidence.** Mach listens with `socket_base::max_listen_connections` and leaves accepted socket send/receive buffers at OS defaults ([`BeastListener.cpp`](https://github.com/machframework/mach/blob/main/src/server/BeastListener.cpp#L89-L102)). Asio exposes `socket_base::receive_buffer_size` / `send_buffer_size`; actual effective values and maximum listen backlog are OS controlled.

**Applicability and risks.** Larger send/receive buffers may matter for large payloads, high bandwidth-delay product, or bursty load, but can increase memory per connection and do little for local small-message benchmarks. Linux `somaxconn` and Windows backlog/socket-buffer behavior differ; setting a requested value does not guarantee that the OS uses it.

**Benchmark.** For buffer options, test large uploads/downloads over a controlled non-loopback link and record goodput, p99, CPU, retransmits, effective socket buffer values, and memory. For backlog, use connection bursts and measure accept failures, connection establishment latency, and queue overflow with documented OS limits. Do not benchmark backlog using only steady-state keep-alive requests.

#### D3. Preserve the platform-specific address-reuse policy; `SO_REUSEPORT` is not a drop-in optimization

**Option and evidence.** Mach uses `SO_EXCLUSIVEADDRUSE` on Windows and `reuse_address(true)` on non-Windows before bind ([listener source](https://github.com/machframework/mach/blob/main/src/server/BeastListener.cpp#L47-L73)). This is a deliberate semantic split, not merely a throughput setting. Linux `SO_REUSEPORT` can support multiple listeners on one endpoint, but Mach currently has one acceptor.

**Applicability and risks.** Adding several per-context acceptors or reuse-port listeners would be an architectural change to distribute accepts; the current single shared context and one acceptor do not justify it. Windows and Linux reuse semantics are not interchangeable. Changing exclusivity/address reuse can alter who may bind the port and create security or deployment surprises.

**Benchmark and recommendation.** Reject changing these options for performance absent evidence that the accept queue is a bottleneck. If accepting is proven limiting under connection churn, separately prototype listener sharding on Linux and a platform-specific Windows design, then measure accepts/s, connection latency, CPU, fairness, and shutdown correctness.

## Suggested benchmark methodology

Use the existing Mach release benchmark record as the baseline rather than inventing a new unrelated suite:

- The recorded harness uses Release builds, `wrk`, 30-second runs, and sequential benchmark suites. Framework results use 16 load-generator threads and 100 connections with five measured runs. Existing CSVs record RPS, average/p50/p90/p99 latency, transfer rate, socket errors, and non-2xx/3xx responses ([environment](https://github.com/machframework/mach/blob/main/benchmarks/results/v1.1.0/environment.md), [framework summary](https://github.com/machframework/mach/blob/main/benchmarks/results/v1.1.0/framework_wrk_summary.csv)).
- Retain the same server revision, routes, request payloads, `wrk` version, Release flags, test order, and machine conditions for baseline/candidate. Record exact Boost and Asio/Beast versions and backend; for Boost 1.92 experiments, use a separate build so results do not silently mix with the current 1.91 record.
- Run repeated A/B trials in alternating order after warm-up, on an otherwise idle machine. Report medians and ranges (or confidence intervals), not the single fastest run. Use the same connection behavior on both variants.
- Test short persistent requests (no-content/plain and JSON), headers/cookies, body binding at small and larger sizes, and larger response payloads. Add a connection-churn workload for accept/session startup, and mixed short/CPU-heavier routes for scheduler fairness.
- Sweep worker counts (1, 2, 4, physical cores, and a suitable oversubscribed setting) and client concurrency (low, 100, and high enough to expose saturation). For per-session memory, include many mostly-idle keep-alive connections, not only fully active load.
- Primary measures: throughput; p50, p90, and p99 latency; CPU utilization/cycles per request; RSS and memory per active connection; allocations/bytes per request for allocator/type-erasure work; connection errors, socket errors, and response correctness. Use platform profilers/counters where available (Linux perf/allocator profiling; Windows ETW/performance counters), with the same collection overhead for both variants.
- Run Linux and Windows independently; do not compare absolute numbers across machines as if they were controlled. Keep platform-specific options (epoll/`io_uring`, IOCP, TCP_NODELAY, backlog) in separately labeled comparisons. Repeat under a network-separated client if tuning TCP behavior, because loopback can hide packet and bandwidth-delay effects.
- Consider a candidate worthwhile only if its gain is repeatable and practically material for the target workload, while correctness is unchanged and tail latency, CPU, or memory do not regress unacceptably. Publish raw runs and environment metadata alongside summary statistics.

## Prioritized recommendations

| Priority | Candidate | Expected impact | Confidence in Mach benefit | Effort / risk |
|---|---|---:|---:|---|
| **Investigate/benchmark first** | Start sessions on the accepted socket strand and measure/remove only a redundant initial dispatch | Low to medium, mostly connection churn | Medium: redundant transition is visible in the code, gain is unmeasured | Low effort; correctness-sensitive strand/lifetime review |
| **Investigate/benchmark first** | Compare 1.91 and 1.92; profile Beast response generator allocation and test one concrete response path | Medium potential | Medium: upstream changes/type-erasure are documented; Mach gain unknown | Low-to-medium; preserve response semantics and Boost support |
| **Likely worthwhile to measure** | Asio continuation scheduling and Linux `io_uring` settings, each as an isolated opt-in experiment | Medium, workload/backend-specific | Low-to-medium; upstream documents rationale, no Mach result | Medium; Boost-version, backend, kernel and latency/fairness risks |
| **Low priority** | `TCP_NODELAY`, socket buffers, flat-buffer reserve/maximum, concrete executor | Low to medium in selected workloads | Low until profiling; OS and workload dependent | Low-to-medium, but buffer sizing and executor propagation need care |
| **Reject for now** | Unsafe locking/concurrency hints in the normal server; changing current address-reuse policy; `SO_REUSEPORT`/multiple acceptors without evidence | Uncertain or none | High confidence these are not safe drop-ins for current architecture | High correctness, portability, operational, or security risk |

## Follow-up issues

No separate implementation issue is justified by research alone. If the proposed benchmarks confirm a stable gain, create narrowly scoped follow-ups for (1) the session executor/initial dispatch, (2) reducing `message_generator` allocation if confirmed by allocation profiling, or (3) a documented opt-in Boost 1.92 runtime/backend configuration. Keep each follow-up tied to raw comparative results and explicit Linux/Windows behavior.
