# Vision and decisions

[Home](../README.md) · [Roadmap](roadmap.md) · [Experiments](experiments.md)

## What success looks like

Run the same battle twice, change how units are stored, and explain exactly why one version scales further. Then connect untrusted clients and measure how much each player must receive to see the right world.

This is a portfolio and learning project for systems programming, networking and performance engineering. RTS battles combine changing populations, dense interactions, shared destinations and hidden information. A small set of rules can exercise all four. A polished game, content pipeline and public deployment are outside the current scope.

Start small. Treat 2,000 units as a useful challenge and eight players with 2,000 each as an example stress case. Neither is a promised capacity. Increase units, density and players independently. Report the workload and hardware with every limit. A million independent position updates say little about a crowded battle.

## Architecture

The diagram describes the target design. Project 1 runs independently with scripted commands. Project 2 hosts the same simulation and adds a trust boundary.

```mermaid
flowchart TD
    C[Untrusted clients] -->|Requests| G
    subgraph Server["Project 2 · one match per process"]
        G[Authenticate and bound requests] --> V[Validate orders and assign ticks]
        F[Filter by player visibility] --> D[Encode snapshot deltas]
    end
    subgraph Core["Project 1 · headless simulation"]
        A[Scenario and scripted orders] --> Q[Ordered commands]
        Q --> T[Advance one tick]
        T --> W[World state]
        W --> H[Canonical state verification]
    end
    V --> Q
    W -->|Ownership and game rules| V
    W --> F
    D -->|Visible updates| C
```

### 01 · Build the core first

**Decision.** One repository, two independently demonstrable projects. Finish a representative headless simulation and study its limits before building transport. Exercise visibility and state extraction early.

**Reason.** Optimizing isolated movement can hide the cost of reading scattered entities, destroying units and producing per-player updates. Simulated clients can exercise those reads without a network stack. Revisit storage if real replication changes the bottleneck.

### 02 · Keep storage inside the simulation

**Decision.** Start with the existing vector of units. The public operations are initialize, advance one tick with ordered commands, export logical state and inspect a player's visible state. Keep pointers, dense indices and library-specific handles private. Use stable logical identities in commands and replays.

**Reason.** Layout changes reshape loops, scheduling and indexing. Let these change together. A universal per-component getter would constrain batching and SIMD. Keep the reference implementation simple enough to check candidates against. Extract shared interfaces only after two implementations reveal what they share.

**Example.** Deleting a unit may move the last packed unit into its slot. A pending order must still address the intended unit. Reject stale IDs even after reuse. Break equal-distance targeting ties by stable ID so compaction cannot choose the winner.

**First candidate.** Try a sparse-set ECS with EnTT against the existing vector before adopting a dependency. Keep movement math, initial conditions and tick count identical. Compare a custom packed slot map with aligned component arrays if the evidence warrants it. Entity selection and overlapping control groups can refer to IDs without relocating units. A shared navigation order can outlive selection.

**Open.** Entity identity, component membership and physical layout are separate decisions. A slot map alone provides no ECS query model. Keep global spatial indices, flow fields and team visibility grids separate from per-unit storage where useful.

### 03 · Define deterministic behavior before optimization

**Decision.** Given compatible rules, the same starting configuration and the same ordered inputs, every tick must produce the same logical state. The runner handles sleeping and profiling. The simulation consumes integer ticks. Rendering may interpolate separately.

Use fixed-point simulation math. Choose precision from map bounds, minimum speed and tick rate. Specify intermediate widths, rounding, overflow, distance calculations and fractional movement. Define the seeded generator, bounded sampling, shuffle and draw order. The current seeded float generator and library shuffle are useful for profiling but insufficient as a portable replay specification.

Define ordering for commands, creation, deletion, ties and parallel merges. A worker finishing early must never decide gameplay. Test repeatability first, then build modes, compilers, architectures and thread counts as available. Cross-platform parity is a learning target. Snapshot clients can work without it. Reject incompatible replay versions initially.

### 04 · Use replay for verification and benchmarking

**Decision.** Record accepted commands at their assigned simulation tick. Replay them through the same tick function. Keep scenario data, command ordering and verification independent of layout. See the [experiment protocol](experiments.md).

**Reason.** A recorded battle freezes the input even when the workload generator changes. It lets us reproduce bugs and compare implementations. An input log alone cannot reproduce a match if its rules or starting content changed.

### 05 · Keep hidden information on the server

**Decision.** The server owns the full world. Clients request actions. Derive identity from the session and check ownership, visibility, limits and game rules. Keep selection and control groups client-side unless a rule needs persistent group state. Expose a versioned protocol to arbitrary client engines. Consider a C ABI only when a local integration needs it.

**Reason.** Full-world lockstep gives clients enough information to reconstruct hidden enemies. Filter before encoding updates, including events and minimap data. Keep full match logs private during play. This reduces information leaks while leaving other threats, including automation, to separate controls. Determinism helps replay. Live bandwidth still depends on visibility, update frequency and encoding.

Start with one match per process for isolation and profiling. Keep mutable state owned by the match. Revisit shared hosting if measured per-process overhead warrants the complexity.

### Movement as the first end-to-end example

One Move order persists across many ticks. The client selects locally and sends one request identifying a set of units and a destination. The server resolves membership, validates each unit and assigns an execution tick. Record the accepted logical order independently of its network encoding.

The group can share route planning. Each unit still has its own speed, position, neighbors and arrival condition. Compare an open field with a narrow crossing. The crossing forces individual decisions even when every unit received the same order.

**Preferred client model to test.** Model C adds local prediction of owned movement to authoritative snapshots. Show the order marker immediately. Reconcile from the server tick and acknowledged orders, then reapply pending inputs. Interpolate remote units between visible samples. Prediction affects presentation only. Keep the snapshot-only client as a comparison and fallback.

**Decision test.** Compare time from click to first visible movement, correction distance and frequency, bytes per second in each direction and server tick cost. Test rejected orders and crowded paths under delay and loss. Prediction can improve responsiveness even when traffic stays identical.

### 06 · Limit scope and preserve learning

Use a 2D simulation initially. Preserve room for surfaces and height where navigation needs them. Defer graphics, elaborate combat, matchmaking and editors. Put new ideas in a backlog until they serve a requirement or a defined learning question.

Build small implementations to understand unfamiliar mechanisms. Prefer established libraries for commodity infrastructure and security. Keep custom code when it teaches something specific or meets a measured need. AI can accelerate familiar implementation. The owner should be able to predict behavior, explain failures and defend trade-offs.

Maintain this page as the decision log. When a decision changes, capture the constraint, alternatives, evidence and reason here. Link to experiments instead of copying results. Track progress only in the roadmap.


### 07 · Experiment before integration

**Decision.** Keep temporary implementations, tests, measurements and a decision record together in one numbered study. Engine code never imports experiments. The [development workflow](experiments.md#profiling-today) builds only the selected study. Promote accepted code once and keep its regression coverage.

**Reason.** This lets one developer abandon or revisit experiments without maintaining every old dependency. A single dev build supports daily iteration. Optimized measurements and Tracy traces use separately compiled versions of the same sources so instrumentation cannot distort the baseline. Sanitizers run separately. Release excludes all investigation targets and their dependencies.
