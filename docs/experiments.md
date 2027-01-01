# Replay and experiments

[Home](../README.md) · [Decisions](design.md) · [Roadmap](roadmap.md)

## Profiling today

Use the same workflow for the engine and a single named experiment. Run these from the repo root on Linux with Bash, Git, CMake 3.21+ for preset schema 3, Ninja, a C++20 compiler and Python 3. The first build fetches dependencies.

```bash
./scripts/dev.sh engine build
./scripts/dev.sh engine test
RTS_REPETITIONS=1 RTS_BENCH_FILTER='units:1000/moving_pct:50' ./scripts/dev.sh engine verify quick
./scripts/dev.sh engine all baseline
```

| Action | Work performed |
|---|---|
| `build` | Configure and build dev targets without taking measurements |
| `run` | Run the optimized executable with the chosen TOML |
| `test` | Run the selected CTest suite |
| `bench` | Test, then run Google Benchmark with JSON output |
| `perf` | Test, then run five counter measurements and a separate sampled recording in fast mode |
| `tracy` | Test, then run the instrumented executable in realtime and save a trace |
| `all` | Test, benchmark, perf and Tracy. A perf failure still allows Tracy to run and makes the command fail |
| `verify` | Run sanitized tests, then optimized tests and benchmarks in separate builds |

`scripts/profile.sh bench|perf|tracy|all [label]` remains an engine shortcut. Set `RTS_CONFIG` to choose the input file. Benchmark defaults to ten repetitions across all cases. Limit work using the filter above. Unit count and moving fraction come from the benchmark case. Look at its effective configuration before comparing results.

Linux perf requires permission to sample user-space hardware counters. Tracy needs a matching `tracy-capture` 0.14.1 on PATH. Allow enough simulated time for the connection. Set `RTS_TRACE_TIMEOUT` above the run duration for traces longer than the default 300 seconds. Memory events cover allocations routed through the tracking resource and live in the trace. Normal runners use the default PMR resource.

### Captures and reproduction

Each execution creates a fresh ignored directory under `captures/engine/` or `captures/experiments/NNN-name/`. The directory name includes UTC time, optional label and a unique suffix. Look for `tests/ctest.log`, `bench/benchmark.json`, `perf/perf-stat.txt`, `perf/perf.data` and `tracy/capture.tracy` according to the action. Check `exit-code.txt` before using partial results.

Each run keeps its input, command log, output, compiler metadata, build cache, compilation database and Git revision. The patch includes tracked edits. The tar archive covers untracked, nonignored files under src, benchmarks, tests, experiments, cmake and scripts. Keep external inputs separately. Review captures before sharing because local paths and source edits may be present.

Run the capture's `reproduce.sh` to repeat it from the same revision, optionally passing a checkout path. It reuses the configuration and benchmark settings. It warns about dirty trees and never applies patches or extracts archives automatically.

### Registering an experiment

Use a unique three-digit ID and a descriptive slug. Keep one study per folder. The following is a future example for `experiments/001-entity-storage/CMakeLists.txt`. No experiment is required for ordinary builds.

```cmake
rts_add_experiment(
    NAME storage
    SOURCES world.cpp workload.cpp
    RUNNER main.cpp
    TESTS test.cpp
    BENCHMARK bench.cpp
)
```

Declare experimental dependencies inside that directory and pass targets via optional `LIBRARIES`. The [CMake helper](../cmake/RtsTargets.cmake) builds storage, storage_tests, storage_bench and storage_tracy in dev. Use one implementation across all four. The runner should respect `RTS_CONFIG`, `RTS_CAPTURE_DIR` and `--mode fast|realtime` like the engine. Use [benchmark support](../benchmarks/support/workload.hpp) for the common workload configuration and throughput counters.

Once the folder exists, run `./scripts/dev.sh experiment 001 build` or `./scripts/dev.sh experiment 001 all baseline`. The script configures only the selected study alongside the engine in `build/dev-001-entity-storage/`. For interactive debugging use `cmake --preset debug -B build/debug-001-entity-storage -DRTS_EXPERIMENT=001-entity-storage` and build that directory.

Start from the [study template](../experiments/TEMPLATE.md). Keep conclusions in the study README. Promote accepted code and durable checks into src, tests and benchmarks. Retire redundant implementations and preserve the revision for historical comparisons.

The [movement benchmark](../benchmarks/movement_bench.cpp) restores the initial vector outside timed execution. Its throughput counts all units each tick, including idle units. A configuration capture describes the workload. It does not yet contain a command history.

## Planned workflow

```mermaid
flowchart TD
    S[Scenario] --> G[Scripted workload]
    G --> A[Accepted orders in tick order]
    L[Live match] --> A
    A --> R[Versioned replay]
    S -->|Initial conditions| R
    R --> B[Baseline]
    R --> C[Candidate]
    B --> V{Same logical state?}
    C --> V
    V -->|Yes| P[Compare timing and memory]
    V -->|No| X[Locate first divergent tick]
```

A **scenario** defines the world at tick zero. A **generator** issues requests as play unfolds. A **replay** freezes the accepted inputs. Record once for a comparison. Rerunning an adaptive bot against each candidate could change the workload.

### Minimum replay contract

- **Header.** Format and simulation versions, map and rules identity, initial configuration, players, seeds, tick rate and end tick. Preserve the referenced content or embed it. A seed alone cannot reconstruct a changed map.
- **Commands.** Execution tick, authoritative order within the tick, issuing player, operation and bounded payload using stable unit IDs. Include external events that affect the match. Exclude rejected requests from simulation playback.
- **Verification.** Checkpoints and final state digest. Compare fields in a specified byte order, sorted by logical ID. Include pending orders, timers, resources, RNG state and any future ID allocation state affecting outcomes. Exclude padding, pointers, capacity, profiling and wall time.
- **Playback.** Validate versions and bounds. Advance every tick through the end, including quiet periods. Replay accepted actions through the same game rules without network timing or bot decisions.

On a mismatch, rerun both versions from the last known good snapshot or from tick zero. Compare every tick, then report the first differing field and relevant orders. Periodic hashes alone only narrow the interval. Use state digests for debugging, never as proof that a client is trustworthy.

### Workload suite

| Scenario | Vary | Question |
|---|---|---|
| Idle, sparse and mass movement | Moving fraction at fixed population | When does an active list pay for itself? |
| Rapid group orders | Selection size and order frequency | How expensive are scattered lookups and queue changes? |
| Reinforcements and deaths | Churn at steady population | Do allocations or compaction cause spikes? |
| Crowded crossing | Units per cell and shared destinations | Where do neighbor scans or route calculations dominate? |
| Sustained battle | Target density and cooldowns | What happens when many units act on the same tick? |
| Per-player extraction | Players, visibility overlap and changed units | How much does preparing client views cost before encoding? |

### Comparing implementations

1. Predict the result and name a failure condition. Change one major factor at a time.
2. Check correctness separately from timing. For layout changes require matching logical state. For intentional rule changes define new invariants and quality metrics, such as arrival rate and stuck units.
3. Use the same replay, hardware, compiler options and instrumentation. Warm up, repeat and report variation. Keep replay I/O and diagnostic hashing outside timed simulation unless measuring their cost.
4. Record p50, p95, p99 and worst tick time, missed deadlines, cycles per unit, memory and allocations. Add cache and branch counters when relevant. At 20 Hz the whole server has 50 ms per tick, including replication.
5. Save a short result in the study README when a study finishes. Include hypothesis, revision, replay identity, environment, commands, results, limitations and decision. Link the capture location.

A useful stopping point is a measured limit with an explanation and a decision. A slower candidate can teach enough to end an experiment.
