#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

usage() {
    echo "Usage: $0 {engine | experiment NNN} {build|run|test|bench|perf|tracy|all|verify} [label]" >&2
    exit 2
}

experiment=""
scope=engine
case ${1:-} in
    engine) shift ;;
    experiment)
        [[ ${2:-} =~ ^[0-9]{3}$ ]] || usage
        matches=(experiments/"$2"-*/CMakeLists.txt)
        if [[ ${#matches[@]} != 1 || ! -f ${matches[0]} ]]; then
            echo "Expected exactly one experiment with ID $2" >&2
            exit 2
        fi
        scope=${matches[0]%/CMakeLists.txt}
        experiment=${scope#experiments/}
        shift 2 ;;
    *) usage ;;
esac

tool=${1:-}
label=${2:-}
[[ $# -le 2 && $label =~ ^[a-zA-Z0-9_.-]*$ ]] || usage
case $tool in
    build|run|test|bench|perf|tracy|all|verify) ;;
    *) usage ;;
esac

# Separate CMake caches keep a selected experiment out of ordinary engine builds.
configure() {
    build="build/$1${experiment:+-$experiment}"
    cmake --preset "$1" -B "$build" -DRTS_EXPERIMENT="$experiment"
    bin="$build/$scope"
    target=rts
    if [[ -n $experiment ]]; then
        read -r target < "$bin/target.txt"
    fi
}

if [[ $tool == build ]]; then
    configure dev
    cmake --build "$build"
    exit
fi

mkdir -p "captures/$scope"
out=$(mktemp -d "$PWD/captures/$scope/$(date -u +%Y%m%dT%H%M%SZ)${label:+-$label}-XXXXXX")
echo "Capture: $out"
trap 'status=$?; echo "$status" > "$out/exit-code.txt"; echo "Capture: $out"' EXIT
cp "${RTS_CONFIG:-rts.toml}" "$out/input.toml"
export RTS_CONFIG="$out/input.toml"
git rev-parse HEAD > "$out/commit.txt"
git status --porcelain > "$out/git-status.txt"
git diff --binary HEAD > "$out/changes.patch"
# Preserve new source files too, without sweeping up unrelated personal files.
git ls-files --others --exclude-standard -z -- src benchmarks tests experiments cmake scripts \
    | tar -cf "$out/untracked.tar" --null -T -
{
    date --iso-8601=seconds
    echo "Scope: $scope Tool: $tool"
    uname -a
    lscpu
    cmake --version
} > "$out/metadata.txt"

args=(engine)
if [[ -n $experiment ]]; then args=(experiment "${experiment:0:3}"); fi
cat > "$out/reproduce.sh" <<'REPLAY'
#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=${1:-$(git -C "$here" rev-parse --show-toplevel)}
[[ $(git -C "$root" rev-parse HEAD) == "$(cat "$here/commit.txt")" ]] || {
    echo "Wrong Git revision. See commit.txt" >&2
    exit 1
}
if [[ -s $here/git-status.txt || -n $(git -C "$root" status --porcelain) ]]; then
    echo "Dirty tree. Check changes.patch and untracked.tar before comparing." >&2
fi
export RTS_CONFIG="$here/input.toml"
REPLAY
printf 'export RTS_BENCH_FILTER=%q RTS_REPETITIONS=%q\n' "${RTS_BENCH_FILTER:-.}" "${RTS_REPETITIONS:-10}" >> "$out/reproduce.sh"
printf '"$root/scripts/dev.sh" %q ' "${args[0]}" >> "$out/reproduce.sh"
printf '%q ' "${args[@]:1}" "$tool" >> "$out/reproduce.sh"
echo >> "$out/reproduce.sh"
chmod +x "$out/reproduce.sh"

# Trace the exact commands, including tool arguments, independently of their output.
exec 3>"$out/commands.log"
BASH_XTRACEFD=3
set -x
exec > >(tee "$out/output.log") 2>&1

prepare() {
    configure "$1"
    cp "$build/CMakeCache.txt" "$out/$1-cache.txt"
    cp "$build/compile_commands.json" "$out/$1-compile.json"
    compiler=$(sed -n 's/^CMAKE_CXX_COMPILER:[^=]*=//p' "$build/CMakeCache.txt")
    "$compiler" --version >> "$out/metadata.txt"
}

select_capture() {
    export RTS_CAPTURE_DIR="$out/$1"
    mkdir -p "$RTS_CAPTURE_DIR"
}

run_tests() {
    select_capture "$1"
    cmake --build "$build" --target "${target}_tests"
    ctest --test-dir "$build" -R "^${target}_tests$" --no-tests=error \
        --output-on-failure --output-log "$RTS_CAPTURE_DIR/ctest.log"
}

run_bench() {
    select_capture bench
    cmake --build "$build" --target "${target}_bench"
    "$bin/${target}_bench" --benchmark_repetitions="${RTS_REPETITIONS:-10}" \
        --benchmark_filter="${RTS_BENCH_FILTER:-.}" \
        --benchmark_out="$RTS_CAPTURE_DIR/benchmark.json" --benchmark_out_format=json
    python3 - "$RTS_CAPTURE_DIR/benchmark.json" <<'PY'
import json, sys
with open(sys.argv[1]) as file:
    rows = json.load(file)["benchmarks"]
if not rows or any(row.get("error_occurred") for row in rows):
    sys.exit("No successful benchmark suite. Check filter and configuration.")
PY
}

run_perf() {
    select_capture perf || return 1
    cmake --build "$build" --target "$target" || return 1
    perf stat -r 5 -e cycles:u,instructions:u,branches:u,branch-misses:u \
        -o "$RTS_CAPTURE_DIR/perf-stat.txt" "$bin/$target" --mode fast || return 1
    perf record -o "$RTS_CAPTURE_DIR/perf.data" -e cycles:u -- "$bin/$target" --mode fast
}

run_tracy() {
    select_capture tracy
    cmake --build "$build" --target "${target}_tracy"
    command -v tracy-capture >/dev/null || { echo "Install tracy-capture to save traces"; return 1; }
    export TRACY_PORT=$((20000 + RANDOM))
    "$bin/${target}_tracy" --mode realtime &
    runner=$!
    if ! timeout "${RTS_TRACE_TIMEOUT:-300}" tracy-capture -a 127.0.0.1 -p "$TRACY_PORT" \
        -o "$RTS_CAPTURE_DIR/capture.tracy"; then
        kill "$runner" 2>/dev/null || true
        wait "$runner" || true
        return 1
    fi
    wait "$runner"
    test -s "$RTS_CAPTURE_DIR/capture.tracy"
}

if [[ $tool == verify ]]; then
    prepare sanitized
    run_tests sanitized
fi
prepare dev
if [[ $tool == run ]]; then
    select_capture run
    cmake --build "$build" --target "$target"
    "$bin/$target"
    exit
fi
run_tests tests
case $tool in
    bench|verify) run_bench ;;
    perf) run_perf ;;
    tracy) run_tracy ;;
    all)
        run_bench
        # A restricted perf installation should not prevent trace collection.
        status=0
        run_perf || { echo "perf failed. Continuing with Tracy." >&2; status=1; }
        run_tracy
        exit "$status" ;;
esac
