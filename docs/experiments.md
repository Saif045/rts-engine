# Replay and experiments

[Home](../README.md) · [Decisions](design.md) · [Roadmap](roadmap.md)

## Profiling today

Run from the repository root. Pick unused capture names. These runs can be expensive.

```bash
bash scripts/profile.sh bench movement-baseline
bash scripts/profile.sh perf movement-counters
bash scripts/profile.sh tracy movement-trace
```

The [profiling script](../scripts/profile.sh) builds the relevant preset and stores run metadata under `captures/<name>/`. The benchmark uses its own unit counts and moving percentages. Check the effective configuration for each case. Linux perf needs access to performance counters. Connect a Tracy viewer or capture tool to collect a trace.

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
5. Save a short result under `docs/experiments/` when a study finishes. Include hypothesis, revision, replay identity, environment, commands, results, limitations and decision. Link the capture location. Retain any untracked inputs separately because a Git diff omits their contents.

A useful stopping point is a measured limit with an explanation and a decision. A slower candidate can teach enough to end an experiment.
