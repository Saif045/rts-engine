# RTS engine

A C++20 systems programming project exploring how many interacting units a deterministic simulation can support and how to replicate that world securely to untrusted clients.

**Current state.** The headless executable moves units in a seeded synthetic workload. It uses floating-point math. Replay, cross-platform determinism and multiplayer are planned.

## Design and plan

- [Vision and decisions](docs/design.md) explains the scope, architecture and trade-offs.
- [Roadmap](docs/roadmap.md) tracks both projects, starting with a detailed simulation plan.
- [Replay and experiments](docs/experiments.md) defines how to compare implementations and investigate divergence.

Markdown is the source of truth. GitHub [renders the Mermaid diagrams](https://docs.github.com/en/get-started/writing-on-github/working-with-advanced-formatting/creating-diagrams) in these pages. For an interactive roadmap, use the optional [Markmap extension](https://marketplace.visualstudio.com/items?itemName=gera2ld.markmap-vscode) in VS Code. Open `docs/roadmap.md` and run **Open as markmap**. The view updates as you edit. Keep exported images out of the repo.

## Run the current workload

From the repo root, use CMake with presets, Ninja and a C++20 compiler. Initial configuration fetches dependencies.

```bash
cmake --preset profile
cmake --build build/profile
ctest --test-dir build/profile --output-on-failure

# 100,000 units, half moving, 30 simulated seconds at 20 Hz
./build/profile/rts --units 100000 --moving_pct 50 --ticks 600 --tick_rate 20 --mode realtime

# Unpaced CPU workload and idle comparison
./build/profile/rts --units 1000000 --moving_pct 100 --ticks 1000 --mode fast
./build/profile/rts --units 1000000 --moving_pct 0 --ticks 1000 --mode fast
```

[Current defaults](rts.toml) come from `rts.toml`. Select another file with `--config` or `RTS_CONFIG`. Named flags override its values, including `--seed`. Set `RTS_CAPTURE_DIR` to save the effective configuration. The `tracy` preset builds the instrumented executable under `build/tracy/`.

See [profiling runs](docs/experiments.md#profiling-today) for capture commands.
