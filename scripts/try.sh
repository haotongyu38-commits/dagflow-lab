#!/usr/bin/env bash
# Build, test, and generate a self-contained offline demo. No package installation.
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"
for cmd in cmake python3; do
  command -v "$cmd" >/dev/null || { echo "Missing dependency: $cmd" >&2; exit 1; }
done
build="$root/build-trial"
mkdir -p "$root/output"
run="$(mktemp -d "$root/output/trial.XXXXXX")"
trap 'echo "Trial files/logs: $run"' EXIT
cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON | tee "$run/configure.log"
cmake --build "$build" --parallel "${DAGFLOW_JOBS:-2}" | tee "$run/build.log"
ctest --test-dir "$build" --output-on-failure | tee "$run/test.log"
"$build/dagflow" --export "$root/data/normal/tasks.csv" "$root/data/normal/deps.csv" 2 Critical "$run/demo_bundle"
"$build/dagflow_benchmark" 1000 5 > "$run/benchmark.csv"
python3 "$root/scripts/make_studio.py" "$run/demo_bundle" "$run/DagFlow_Studio.html"
printf '\nTrial ready: %s\nOpen in browser: %s/DagFlow_Studio.html\nCLI: %s/dagflow\nBenchmark CSV: %s/benchmark.csv\n' "$run" "$run" "$build" "$run"
