## Running the RTS simulation

```bash
./build/<preset>/rts <units> <moving_percentage> <ticks> <mode>
```

| Argument | Description |
|---|---|
| `units` | Number of units to initialize |
| `moving_percentage` | Percentage of units initially moving (0–100) |
| `ticks` | Number of simulation ticks to execute |
| `mode` | `realtime` for paced execution or `fast` for unpaced execution |

### Examples

```bash
# Tracy: 100K units, 50% moving, 30 seconds at 20 Hz
./build/tracy/rts 100000 50 600 realtime

# CPU profiling: 1M units, all moving
./build/profile/rts 1000000 100 1000 fast

# Idle army
./build/profile/rts 100000 0 1000 fast
```

Simulation duration = tick count / tick rate.