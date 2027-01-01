---
markmap:
  initialExpandLevel: 2
  maxWidth: 320
---

# RTS engine roadmap

## Project 1 · Deterministic simulation

### 0 · Measurement tools in place

- [x] Configure synthetic runs with TOML and CLI overrides.
- [x] Separate realtime pacing from fast execution.
- [x] Add movement tests, sanitizer presets, Tracy, perf and Google Benchmark.
- [x] Capture run configuration, build metadata and working tree changes.
- [x] Isolate experimental targets and captures. Keep release free of development tools.
- [x] Share workload configuration and counters across benchmarks.

### First study · Entity storage

- [ ] Keep vector movement as the baseline and test EnTT with identical floating-point movement rules.
- [ ] Check entity lifetime, mixed movement, deletion and stale handles before timing.
- [ ] Compare iteration and membership costs across populations and moving fractions.
- [ ] Record the choice before promoting code. Leave fixed-point changes for the next comparison.

### 1 · World and tick through movement

- [ ] Separate world state and single-tick execution from the clock in the runner.
- [ ] Trace a mixed-speed group toward one goal on open ground. Advance until arrival without repeating the input.
- [ ] Measure tick computation separately from pacing. Report p50, p99, deadline misses and accumulated lateness.
- [ ] Choose fixed-point range and resolution from explicit world bounds.
  - Test zero speed, negative directions, diagonals and exact arrival.
  - Check maximum distance, overflow and speed below one subunit per tick.
  - Specify integer square root and how fractional progress carries forward.
- [ ] Make world generation reproducible.
  - Freeze seed expansion, integer sampling and shuffle order with test vectors.
  - Check in a tiny expected starting world.
- [ ] Compare canonical state after each tick in fast and paced runs.
- Exit when identical initial inputs produce identical tick traces across repeated debug and optimized runs.

### 2 · Identity and orders

- [ ] Add stable IDs, player ownership and deterministic spawn order.
- [ ] Define Move and Stop with a tick, player, sequence and unit IDs.
- [ ] Redirect half a moving group. Verify the rest keep their orders and that changing UI selection has no simulation effect.
- [ ] Specify duplicate, stale, late and conflicting order behavior.
- [ ] Test deletion, slot reuse, invalid ownership and two orders on one tick.
- Exit when compacting storage cannot redirect an order or change a tie result.

### 3 · Record and replay

- [ ] Separate scenario initialization from scripted input generation.
- [ ] Version the replay header and command records. Bound lengths and counts.
- [ ] Record accepted commands and final tick. Play back without the generator.
- [ ] Compare state checkpoints and report the first divergent tick in diagnostic mode.
- [ ] Test empty input, trailing idle ticks, truncated files and incompatible rules.
- Exit when a fresh process reproduces a recorded run and a changed command triggers a useful mismatch.

### 4 · Representative interactions

- [ ] Add a simple spatial grid. Check queries against brute force on small worlds.
- [ ] Compare the same group in open terrain and at a choke point. Track arrival time, overlaps and stuck units.
- [ ] Separate route planning from local avoidance and final spacing. Compare individual A* paths with a shared flow field for common goals.
- [ ] Export timestamped visible movement samples. Measure how often direction and speed change before choosing a wire format.
- [ ] Add nearest-target combat, damage, death and reinforcements.
- [ ] Exercise ownership, costs and cooldowns with a minimal production rule.
- [ ] Compute team visibility and extract per-player views for synthetic clients.
- [ ] Record a crowded crossing, a sustained battle and a high-churn scenario.
- Exit when one replay exercises movement, combat, lifecycle changes and visibility together.

### 5 · Establish limits

- [ ] Define hardware, target tick rate, latency budget and memory ceiling for a run.
- [ ] Sweep unit count, moving fraction, local density and player count separately.
- [ ] Capture per-system cost, tick percentiles, allocations and state extraction cost.
- [ ] Identify where the budget first fails. Repeat around that boundary.
- Exit with a reproducible baseline and one evidence-backed bottleneck.

### 6 · Optimize and consolidate

- [ ] Select one experiment based on the baseline.
  - Storage and iteration — packed handles, active lists, EnTT, AoS or SoA.
  - Navigation — route reuse, spatial sorting or alternative grid sizes.
  - Execution — allocation strategy, SIMD or deterministic parallel work.
- [ ] Verify behavior, then measure the candidate against the same replay suite.
- [ ] Test other compilers and architectures when available. Vary worker counts for parallel code.
- [ ] Keep the simplest version meeting the chosen targets. Record failed hypotheses too.
- Exit when the limits are explained and the core can produce bounded per-player views. Document unmet targets before moving on.

## Project 2 · Authoritative multiplayer

### 1 · Host one match

- [ ] Wrap the simulation in a dedicated process with a versioned protocol.
- [ ] Connect scripted clients on loopback using an established transport.
- [ ] Bind authenticated sessions to players. Bound parsing, queues and command rates.
- Exit when invalid traffic cannot issue unauthorized orders and accepted orders replay offline.

### 2 · Replicate visible state

- [ ] Start with full per-player snapshots. Test enemies entering and leaving vision.
- [ ] Check events, targeting responses and minimap data for hidden information.
- [ ] Measure bytes per client and server encoding time in the Project 1 battles.
- [ ] Compare ID lists, roster bitsets and versioned group references on the same orders. Test stale membership and reuse.
- Exit when clients reconstruct their permitted view and hidden state stays private.

### 3 · Test prediction and network constraints

- [ ] Test loss, delay, jitter, reordering and reconnects.
- [ ] Compare snapshots alone with [predicted movement](design.md#movement-as-the-first-end-to-end-example) using identical traffic first. Measure response time and correction errors.
- [ ] Compare regular position updates with movement segments and periodic corrections in open ground and congestion.
- [ ] Compare acknowledged deltas, quantization and update priorities against full snapshots.
- [ ] Recover with a fresh baseline when a delta dependency is missing.
- Exit when clients converge after loss and stay within the chosen bandwidth budget.

### 4 · Demonstrate scale

- [ ] Increase clients and units independently. Profile simulation, replication and transport together.
- [ ] Document the engine-independent client contract and a minimal client example.
- [ ] Revisit core choices using measured server costs.
- Exit with a reproducible multiplayer demonstration and documented limits.
