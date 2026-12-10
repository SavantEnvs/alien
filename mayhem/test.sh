#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's own gtest suites for the CUDA-free libraries (built by build.sh with normal flags):
# BaseTests (Markdown parser, documentation reader, string helpers, call stacks) and NetworkTests
# (MCP JSON-RPC server, MCP arguments/JSON, network resource tree). Counts come from gtest's XML
# report; a runner that produces no report (missing, crashed, or neutered) counts as a failure.
passed=0; failed=0; skipped=0
OUT="${TMPDIR:-/tmp}/alien-gtest.$$"
mkdir -p "$OUT"
for suite in BaseTests NetworkTests; do
  bin="$SRC/build-mayhem/test/$suite/$suite"
  if [ ! -x "$bin" ]; then
    echo "missing test runner $bin (build.sh must build it)" >&2
    failed=$((failed + 1)); continue
  fi
  rm -f "$OUT/$suite.xml"
  "$bin" --gtest_output="xml:$OUT/$suite.xml"
  rc=$?
  if [ ! -s "$OUT/$suite.xml" ]; then
    echo "$suite produced no report (exit $rc)" >&2
    failed=$((failed + 1)); continue
  fi
  read -r t f d s < <(sed -n 's/.*<testsuites tests="\([0-9]*\)" failures="\([0-9]*\)" disabled="\([0-9]*\)" errors="\([0-9]*\)".*/\1 \2 \3 \4/p' "$OUT/$suite.xml" | head -1)
  sk=$(grep -c '<skipped' "$OUT/$suite.xml" || true)
  if [ -z "${t:-}" ] || [ "$t" -eq 0 ]; then
    echo "$suite ran no tests" >&2
    failed=$((failed + 1)); continue
  fi
  f=$((f + s))
  passed=$((passed + t - f - sk)); failed=$((failed + f)); skipped=$((skipped + sk))
  [ "$rc" -eq 0 ] || [ "$f" -gt 0 ] || { echo "$suite exited $rc with no failed test" >&2; failed=$((failed + 1)); }
done
rm -rf "$OUT"
emit_ctrf "gtest" "$passed" "$failed" "$skipped"
