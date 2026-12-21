#!/usr/bin/env bash
set -euo pipefail

SRC=/src
BUILD_ROOT=/build
JOBS="${CREACT_CI_JOBS:-$(nproc)}"

fail() {
    echo "::error::$*"
    exit 1
}

configure_and_build() {
    local dir="$1"
    local build_type="$2"
    shift 2
    cmake -S "$SRC" -B "$dir" -G Ninja \
        -DCMAKE_BUILD_TYPE="$build_type" \
        -DCREACT_BUILD_TESTS=ON \
        -DCREACT_DEPS_CACHE=/deps \
        "$@"
    cmake --build "$dir" -j"$JOBS"
}

job_ts() {
    cd "$SRC"
    bun install --frozen-lockfile
    bun run generate --check wire capabilities ring-fixtures
    bun run build:tooling
    bun run check
    bun run typecheck
    bun run test
}

assert_sanitized() {
    local bin="$1/runtime/tests/unit/creact_unit_tests"
    grep -qa __asan_init "$bin" \
        || fail "no __asan_init in $bin, so CREACT_ENABLE_SANITIZERS did nothing"
    echo "ASan is linked into $bin."
}

assert_unsanitized() {
    local bin="$1/runtime/tests/unit/creact_unit_tests"
    if grep -qa __asan_init "$bin"; then
        fail "__asan_init present without CREACT_ENABLE_SANITIZERS, so the sanitizer assertion proves nothing"
    fi
    echo "No ASan in the default build, as expected."
}

assert_json_protocol() {
    local log="$1/unit.log"
    "$1/runtime/tests/unit/creact_unit_tests" \
        -tc="command ring: the build switch decides whether the ring is installed*" > "$log" 2>&1 \
        || { cat "$log"; fail "the engine installed a command ring although CREACT_COMMAND_RING=OFF"; }
    grep -qE 'test cases: +1 \| +1 passed' "$log" \
        || { cat "$log"; fail "the ring-off case was skipped, so CREACT_COMMAND_RING=OFF did nothing"; }
    echo "The host fell back to the JSON encoding."
}

report_skipped_cases() {
    local report="$1"
    [ -f "$report" ] || fail "the unit suite wrote no skip report to $report"
    cat "$report"
    if ! head -n1 "$report" | grep -q '^\[creact_unit\] 0 test case'; then
        echo "::warning::$(head -n1 "$report")"
    fi
}

run_unit_suite() {
    local dir="$1"
    local needs_gl="$2"
    local status=0
    local runner=()

    export CREACT_SKIP_REPORT="$dir/skipped-cases.txt"
    export CREACT_REQUIRE_SYSTEM_FONT=1
    export CREACT_REQUIRE_LOCALE=1
    export CREACT_REQUIRE_SVG=1
    export CREACT_MAX_SKIPPED=0
    if [ "$needs_gl" = yes ]; then
        export CREACT_REQUIRE_GL=1
        export LIBGL_ALWAYS_SOFTWARE=1
        runner=(xvfb-run -a -s "-screen 0 1280x720x24")
    fi

    rm -f "$CREACT_SKIP_REPORT"
    "${runner[@]}" ctest --test-dir "$dir" --output-on-failure --no-tests=error || status=$?
    report_skipped_cases "$CREACT_SKIP_REPORT"
    [ "$status" -eq 0 ] || fail "the unit suite failed in $dir"
}

job_cpp() {
    local id="$1"
    local dir="$BUILD_ROOT/$id"
    local build_type=Release
    local needs_gl=yes
    local args=()

    case "$id" in
        default) ;;
        json-protocol) args=(-DCREACT_COMMAND_RING=OFF) ;;
        debug)
            build_type=Debug
            args=(-DCMAKE_CXX_FLAGS=-D_GLIBCXX_ASSERTIONS)
            ;;
        sdl3gpu-only)
            needs_gl=no
            args=(-DCREACT_BACKEND_OPENGL=OFF)
            ;;
        opengl-only) args=(-DCREACT_BACKEND_SDL3GPU=OFF -DCREACT_BACKEND_OPENGL=ON) ;;
        sanitizers)
            build_type=RelWithDebInfo
            args=(-DCREACT_ENABLE_SANITIZERS=ON -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++)
            ;;
        *) fail "unknown cpp job '$id'" ;;
    esac

    configure_and_build "$dir" "$build_type" "${args[@]}"

    case "$id" in
        sanitizers) assert_sanitized "$dir" ;;
        default) assert_unsanitized "$dir" ;;
        json-protocol) assert_json_protocol "$dir" ;;
    esac

    if [ "$id" = sanitizers ]; then
        export ASAN_OPTIONS=detect_leaks=0
        export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
    fi
    run_unit_suite "$dir" "$needs_gl"
}

job_consumer() {
    local consumer="$SRC/runtime/tests/consumer"

    cmake -S "$consumer" -B "$BUILD_ROOT/consumer-subdir" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCREACT_DEPS_CACHE=/deps \
        -DCREACT_CONSUMER_VIA=add_subdirectory \
        -DCREACT_BACKEND_SDL3GPU=OFF
    cmake --build "$BUILD_ROOT/consumer-subdir" -j"$JOBS"
    ctest --test-dir "$BUILD_ROOT/consumer-subdir" --output-on-failure --no-tests=error

    cmake -S "$consumer" -B "$BUILD_ROOT/consumer-fetch" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCREACT_DEPS_CACHE=/deps \
        -DCREACT_CONSUMER_VIA=FetchContent \
        -DCREACT_CONSUMER_CREACT_DIR="$SRC" \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF
    cmake --build "$BUILD_ROOT/consumer-fetch" -j"$JOBS"
    ctest --test-dir "$BUILD_ROOT/consumer-fetch" --output-on-failure --no-tests=error

    local nofetch="$BUILD_ROOT/consumer-nofetch"
    rm -rf "$nofetch"
    set +e
    cmake -S "$consumer" -B "$nofetch" -G Ninja \
        -DCREACT_BACKEND_SDL3GPU=OFF -DCREACT_FETCH_DEPS=OFF \
        > "$BUILD_ROOT/nofetch.log" 2>&1
    local status=$?
    set -e
    cat "$BUILD_ROOT/nofetch.log"

    [ "$status" -ne 0 ] || fail "configured with CREACT_FETCH_DEPS=OFF and nothing provided"
    tr -s ' \n' ' ' < "$BUILD_ROOT/nofetch.log" | grep -q 'CREACT_FETCH_DEPS is' \
        || fail "configure failed, but not with creact's CREACT_FETCH_DEPS message"
    if ls "$nofetch"/_deps/*-src >/dev/null 2>&1; then
        fail "a dependency was downloaded although CREACT_FETCH_DEPS=OFF"
    fi
}

job_windows_cross() {
    configure_and_build "$BUILD_ROOT/windows-x64" Release \
        -DCMAKE_TOOLCHAIN_FILE="$SRC/docker/toolchains/x86_64-w64-mingw32.cmake" \
        -DCREACT_DXC_EXE=/opt/dxc/bin/dxc \
        -DCREACT_GLSLC_EXE=/usr/bin/glslc
    file "$BUILD_ROOT/windows-x64/runtime/tests/unit/creact_unit_tests.exe"
}

job_macos_cross() {
    local missing=0
    for f in /opt/mac/MacOSX.sdk /opt/mac/libclang_rt.osx.a; do
        if [ ! -e "$f" ]; then
            echo "missing: $f"
            missing=1
        fi
    done
    if [ "$missing" -ne 0 ]; then
        fail "CREACT_MACOS_SDK_DIR must point at a host directory containing MacOSX.sdk and libclang_rt.osx.a."
    fi

    local resource_dir
    resource_dir="$(clang -print-resource-dir)"
    mkdir -p "$resource_dir/lib/darwin"
    cp /opt/mac/libclang_rt.osx.a "$resource_dir/lib/darwin/"

    export PKG_CONFIG_LIBDIR=/nonexistent PKG_CONFIG_PATH=/nonexistent PKG_CONFIG=/bin/false
    configure_and_build "$BUILD_ROOT/macos-arm64" Release \
        -DCMAKE_TOOLCHAIN_FILE="$SRC/docker/toolchains/arm64-apple-darwin.cmake"
    file "$BUILD_ROOT/macos-arm64/runtime/tests/unit/creact_unit_tests"
}

job="${1:-}"
case "$job" in
    ts) job_ts ;;
    cpp-*) job_cpp "${job#cpp-}" ;;
    consumer) job_consumer ;;
    windows-cross) job_windows_cross ;;
    macos-cross) job_macos_cross ;;
    *) fail "usage: ci.sh ts|cpp-<id>|consumer|windows-cross|macos-cross" ;;
esac
