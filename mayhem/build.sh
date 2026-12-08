#!/usr/bin/env bash
# mayhem/build.sh — build matplot++ (sanitized) + its libFuzzer harnesses, and the known-answer
# selftest (normal flags) that mayhem/test.sh runs. Runs as `mayhem` in /mayhem; re-runnable offline.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# Upstream's CMake options for a plain static library. The optional CImg codecs/maths libs are
# disabled so CImg only uses its built-in loaders (and the build has no extra link deps).
CMAKE_OPTS=(
  -DCMAKE_BUILD_TYPE=Release
  -DBUILD_SHARED_LIBS=OFF
  -DMATPLOTPP_BUILD_EXAMPLES=OFF -DMATPLOTPP_BUILD_TESTS=OFF
  -DMATPLOTPP_BUILD_INSTALLER=OFF -DMATPLOTPP_BUILD_PACKAGE=OFF
  -DMATPLOTPP_WITH_OPENCV=OFF -DMATPLOTPP_BUILD_HIGH_RESOLUTION_WORLD_MAP=OFF
  -DMATPLOTPP_BUILD_WITH_SANITIZERS=OFF -DMATPLOTPP_BUILD_WITH_PEDANTIC_WARNINGS=OFF
  -DCMAKE_DISABLE_FIND_PACKAGE_JPEG=ON -DCMAKE_DISABLE_FIND_PACKAGE_TIFF=ON
  -DCMAKE_DISABLE_FIND_PACKAGE_ZLIB=ON -DCMAKE_DISABLE_FIND_PACKAGE_PNG=ON
  -DCMAKE_DISABLE_FIND_PACKAGE_LAPACK=ON -DCMAKE_DISABLE_FIND_PACKAGE_BLAS=ON
  -DCMAKE_DISABLE_FIND_PACKAGE_FFTW=ON -DCMAKE_DISABLE_FIND_PACKAGE_X11=ON
  -DCMAKE_DISABLE_FIND_PACKAGE_OpenCV=ON
)

# 1) Sanitized + instrumented library (the fuzzed code). Coverage instrumentation for the library
#    objects comes from -fsanitize=fuzzer-no-link.
#    UBSan's pointer-overflow check is relaxed for the library: the bundled CImg's
#    cimg::split_filename() (3rd_party/cimg/CImg.h:6401) computes strchr(...)+1 on a NULL result for
#    every file name, so it halts on every imread() before any image byte is parsed. ASan and the rest
#    of UBSan stay on and halting. Only applied when sanitizers are on.
UB_RELAX=""
case "$SANITIZER_FLAGS" in *undefined*) UB_RELAX="-fno-sanitize=pointer-overflow" ;; esac
#    CMAKE_*_FLAGS_RELEASE is overridden to plain -O1, which drops CMake's -DNDEBUG on purpose: the
#    library's assert()s (e.g. util/contourc.cpp's contour-tree invariants) stay live so an invariant
#    violation aborts at its cause instead of being hidden (never hide an assert with -DNDEBUG).
FUZZ_FLAGS="$SANITIZER_FLAGS $UB_RELAX $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
cmake -S . -B build-fuzz -G Ninja "${CMAKE_OPTS[@]}" \
  -DCMAKE_C_FLAGS="$FUZZ_FLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS" \
  -DCMAKE_C_FLAGS_RELEASE="-O1" -DCMAKE_CXX_FLAGS_RELEASE="-O1"
cmake --build build-fuzz -j"$MAYHEM_JOBS" --target matplot nodesoup

libs_of() {  # <build dir> -> include flags + static libs
  local b="$1"
  local mpl nds exp
  mpl=$(find "$b" -name libmatplot.a | head -1)
  nds=$(find "$b" -name libnodesoup.a | head -1)
  exp=$(dirname "$(dirname "$(dirname "$(find "$b" -path '*matplot/detail/exports.h' | head -1)")")")
  echo "-I$SRC/source -I$exp $mpl $nds"
}
FUZZ_LIBS=$(libs_of build-fuzz)

# 2) Harnesses: libFuzzer binary + standalone reproducer each.
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/standalone_main.o
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build-fuzz/lsan_off.o
TARGETS="fuzz_lines fuzz_contours fuzz_parallel fuzz_imread fuzz_histogram fuzz_linespec fuzz_surfaces fuzz_network fuzz_text fuzz_charts"
for t in $TARGETS; do
  # shellcheck disable=SC2086
  $CXX -std=c++17 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS -c "mayhem/harnesses/$t.cpp" \
    $(echo $FUZZ_LIBS | tr ' ' '\n' | grep '^-I' | tr '\n' ' ') -o "build-fuzz/$t.o"
  # shellcheck disable=SC2086
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "build-fuzz/$t.o" build-fuzz/lsan_off.o \
    $(echo $FUZZ_LIBS | tr ' ' '\n' | grep -v '^-I' | tr '\n' ' ') -lpthread -lm -o "/mayhem/$t"
  # shellcheck disable=SC2086
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "build-fuzz/$t.o" build-fuzz/standalone_main.o build-fuzz/lsan_off.o \
    $(echo $FUZZ_LIBS | tr ' ' '\n' | grep -v '^-I' | tr '\n' ' ') -lpthread -lm -o "/mayhem/$t-standalone"
done

# 3) Known-answer selftest with the project's normal flags (independent, unsanitized build).
cmake -S . -B build-tests -G Ninja "${CMAKE_OPTS[@]}" \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build build-tests -j"$MAYHEM_JOBS" --target matplot nodesoup
TEST_LIBS=$(libs_of build-tests)
# shellcheck disable=SC2086
$CXX -std=c++17 -O1 $COVERAGE_FLAGS mayhem/selftest.cpp $TEST_LIBS -lpthread -lm -o build-tests/mpp_selftest
