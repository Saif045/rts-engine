#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

tool="${1:-bench}"
name="${2:-$(date +%Y%m%d-%H%M%S)}"

case "$tool" in
    bench|perf|tracy|all) ;;
    *)
        echo "Usage: $0 [bench|perf|tracy|all] [name]"
        exit 1
        ;;
esac

out="$PWD/captures/$name"

mkdir -p captures
mkdir "$out"


# ==================== Configuration ====================

cp "${RTS_CONFIG:-rts.toml}" "$out/input.toml"

export RTS_CONFIG="$out/input.toml"


# ==================== Metadata ====================

git rev-parse HEAD > "$out/commit.txt"
git status --porcelain > "$out/git-status.txt"
git diff --binary HEAD > "$out/changes.patch"

{
    date --iso-8601=seconds
    echo "Tool: $tool"
    echo "Commit: $(git rev-parse HEAD)"

    uname -a
    lscpu
    cmake --version
} > "$out/metadata.txt"

if [[ -s "$out/git-status.txt" ]]; then
    echo "WARNING: Experiment uses uncommitted changes."
fi


# ==================== Reproduction ====================

cat > "$out/reproduce.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
root="${1:-$(cd "$here/../.." && pwd)}"

expected="$(cat "$here/commit.txt")"
actual="$(git -C "$root" rev-parse HEAD)"

if [[ "$expected" != "$actual" ]]; then
    echo "Wrong Git revision. Expected: $expected"
    exit 1
fi

if [[ -s "$here/git-status.txt" ]]; then
    echo "WARNING: Original capture had uncommitted changes."
fi

if [[ -n "$(git -C "$root" status --porcelain)" ]]; then
    echo "WARNING: Current repository has uncommitted changes."
fi
EOF

printf 'RTS_CONFIG="$here/input.toml" "$root/scripts/profile.sh" %q\n' \
    "$tool" >> "$out/reproduce.sh"

chmod +x "$out/reproduce.sh"


# ==================== Logging ====================

run_logged() {
    {
        printf '%q ' "$@"
        printf '\n'
    } | tee -a "$out/output.log"

    "$@" 2>&1 | tee -a "$out/output.log"
}

record_build() {
    local preset="$1"

    {
        echo "Build preset: $preset"

        grep -E '^(CMAKE_CXX_COMPILER|CMAKE_CXX_FLAGS|CMAKE_CXX_FLAGS_RELWITHDEBINFO|CMAKE_BUILD_TYPE|RTS_ENABLE_TRACY|RTS_BUILD_BENCHMARKS):' \
            "build/$preset/CMakeCache.txt"

        compiler="$(sed -n 's/^CMAKE_CXX_COMPILER:[^=]*=//p' \
            "build/$preset/CMakeCache.txt")"

        "$compiler" --version
    } >> "$out/metadata.txt"
}


# ==================== Profile Build ====================

if [[ "$tool" == "bench" || "$tool" == "perf" || "$tool" == "all" ]]; then
    run_logged cmake --preset profile
    run_logged cmake --build build/profile

    record_build profile

    run_logged ctest --test-dir build/profile --output-on-failure
fi


# ==================== Google Benchmark ====================

if [[ "$tool" == "bench" || "$tool" == "all" ]]; then
    export RTS_CAPTURE_DIR="$out/bench"

    run_logged ./build/profile/rts_bench \
        --benchmark_repetitions=10 \
        --benchmark_out="$out/benchmark.json" \
        --benchmark_out_format=json
fi


# ==================== Linux perf ====================

if [[ "$tool" == "perf" || "$tool" == "all" ]]; then
    export RTS_CAPTURE_DIR="$out/perf"

    run_logged perf stat -r 5 \
        -e cycles:u,instructions:u,branches:u,branch-misses:u \
        -o "$out/perf-stat.txt" \
        ./build/profile/rts --mode fast
fi


# ==================== Tracy ====================

if [[ "$tool" == "tracy" || "$tool" == "all" ]]; then
    export RTS_CAPTURE_DIR="$out/tracy"

    run_logged cmake --preset tracy
    run_logged cmake --build build/tracy

    record_build tracy

    run_logged ./build/tracy/rts --mode realtime
fi

echo "Experiment saved to: $out"