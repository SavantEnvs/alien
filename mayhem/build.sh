#!/usr/bin/env bash
#
# mayhem/build.sh — builds the alien fuzz harnesses and the upstream unit tests.
#
# Upstream's CMake build needs CUDA, vcpkg and Vulkan, none of which the parsers under test use.
# mayhem/Makefile compiles the CUDA-free libraries (Base, Data, Persister/Interface, Network and
# McpTools/Impl/JsonPath.cpp) straight from source/ against the Debian -dev packages the Dockerfile
# installs (boost, cereal, zstd, md4c, openssl, gtest). Build trees live under build-mayhem/
# (gitignored by upstream's `build*/`), so the script is re-runnable and works on a git-clean tree.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
B="$SRC/build-mayhem"
LIBS="-lboost_json -lzstd -lmd4c -lssl -lcrypto -lpthread"
CXXSTD="-std=c++23 -w -I$SRC/source -I$SRC/external -DCPPHTTPLIB_OPENSSL_SUPPORT"

# 1) The project, sanitized + coverage-instrumented, as one static library.
FUZZ_FLAGS="-O1 $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
make -f mayhem/Makefile -j"$MAYHEM_JOBS" BUILD="$B/fuzz" FLAGS="$FUZZ_FLAGS" CXX="$CXX" "$B/fuzz/libalien.a"

# 2) Each harness twice: libFuzzer binary and run-once standalone reproducer.
mkdir -p "$B/fuzz/harness"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$B/fuzz/harness/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/fuzz/harness/standalone_main.o"
TARGETS="fuzz_simulation fuzz_genome fuzz_parameters fuzz_json_desc fuzz_markdown fuzz_network_resource fuzz_jsonpath fuzz_mcp_server"
echo $TARGETS | tr ' ' '\n' | xargs -P "$MAYHEM_JOBS" -I{} \
  $CXX $CXXSTD $FUZZ_FLAGS -c "mayhem/harnesses/{}.cpp" -o "$B/fuzz/harness/{}.o"
for t in $TARGETS; do
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/fuzz/harness/$t.o" "$B/fuzz/harness/lsan_off.o" \
    "$B/fuzz/libalien.a" $LIBS -o "$SRC/$t"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$B/fuzz/harness/$t.o" "$B/fuzz/harness/standalone_main.o" "$B/fuzz/harness/lsan_off.o" \
    "$B/fuzz/libalien.a" $LIBS -o "$SRC/$t-standalone"
done

# 3) Upstream's own unit tests (Base + Network gtest suites), with normal flags, for test.sh.
TEST_FLAGS="-O1 $COVERAGE_FLAGS"
make -f mayhem/Makefile -j"$MAYHEM_JOBS" BUILD="$B/test" FLAGS="$TEST_FLAGS" CXX="$CXX" "$B/test/libalien.a"
build_tests() {  # <name> <dir>
  local name="$1" dir="$2" objs="" f
  mkdir -p "$B/test/$name"
  for f in "$SRC/$dir"/*.cpp; do objs="$objs $B/test/$name/$(basename "${f%.cpp}").o"; done
  ls "$SRC/$dir"/*.cpp | xargs -P "$MAYHEM_JOBS" -I{} sh -c \
    '$0 $1 -c "$2" -o "$3/$(basename "${2%.cpp}").o"' "$CXX" "$CXXSTD $TEST_FLAGS" {} "$B/test/$name"
  $CXX $TEST_FLAGS $objs "$B/test/libalien.a" -lgtest $LIBS -o "$B/test/$name/$name"
}
build_tests BaseTests source/Base/Tests
build_tests NetworkTests source/Network/Tests
