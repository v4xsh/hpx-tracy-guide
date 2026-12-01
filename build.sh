#!/usr/bin/env bash
# Copyright (c) 2026 Vansh Dobhal
#
# SPDX-License-Identifier: BSL-1.0
# Distributed under the Boost Software License, Version 1.0. (See accompanying
# file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

# Builds HPX with Tracy, the Tracy tools and the examples of this guide.
#
#   ./build.sh hpx        clone (if needed), configure, build and install HPX
#   ./build.sh tracy      clone Tracy and build tracy-capture,
#                         tracy-csvexport and tracy-profiler
#   ./build.sh examples   build the examples against the installed HPX
#   ./build.sh            all three, in this order
#
# Every setting below can be overridden from the environment, for example
#   JOBS=4 LOCK_EVENTS=ON ./build.sh hpx

set -euo pipefail

GUIDE_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
WORK_DIR=${WORK_DIR:-$GUIDE_DIR/work}

HPX_REPO=${HPX_REPO:-https://github.com/TheHPXProject/hpx.git}
HPX_REF=${HPX_REF:-master}
HPX_SRC=${HPX_SRC:-$WORK_DIR/hpx}
HPX_BUILD=${HPX_BUILD:-$WORK_DIR/hpx-build}
HPX_PREFIX=${HPX_PREFIX:-$WORK_DIR/hpx-install}
BUILD_TYPE=${BUILD_TYPE:-Release}

# Lock events are off in HPX by default because they cost time even when no
# profiler is connected. The lock example needs them.
LOCK_EVENTS=${LOCK_EVENTS:-OFF}
# Record a call stack with every HPX message (slower, off by default).
MESSAGE_CALLSTACKS=${MESSAGE_CALLSTACKS:-OFF}
# HPX uses tcmalloc by default; "system" avoids the extra dependency.
MALLOC=${MALLOC:-system}

# Use the same Tracy version for the tools as HPX uses for its client.
TRACY_TAG=${TRACY_TAG:-v0.14.1}
TRACY_SRC=${TRACY_SRC:-$WORK_DIR/tracy}
TRACY_BIN=${TRACY_BIN:-$WORK_DIR/tracy-bin}
BUILD_PROFILER=${BUILD_PROFILER:-ON}
# Extra CMake options for tracy-profiler, e.g. -DLEGACY=ON for X11 on Linux
PROFILER_CMAKE_ARGS=${PROFILER_CMAKE_ARGS:-}

EXAMPLES_BUILD=${EXAMPLES_BUILD:-$WORK_DIR/examples-build}
JOBS=${JOBS:-$(nproc)}

build_hpx() {
    # HPX_REF can be a branch, a tag or a commit
    if [ ! -d "$HPX_SRC" ]; then
        git clone "$HPX_REPO" "$HPX_SRC"
        git -C "$HPX_SRC" checkout "$HPX_REF"
    fi

    # HPX_WITH_TRACY downloads the Tracy client (HPX_WITH_TRACY_TAG,
    # default v0.14.1) and builds it into the HPX core library.
    cmake -S "$HPX_SRC" -B "$HPX_BUILD" -G Ninja \
        -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
        -DCMAKE_INSTALL_PREFIX="$HPX_PREFIX" \
        -DHPX_WITH_TRACY=ON \
        -DHPX_WITH_TRACY_TAG="$TRACY_TAG" \
        -DHPX_WITH_TRACING_LOCK_EVENTS="$LOCK_EVENTS" \
        -DHPX_WITH_TRACING_MESSAGE_CALLSTACKS="$MESSAGE_CALLSTACKS" \
        -DHPX_WITH_MALLOC="$MALLOC" \
        -DHPX_WITH_FETCH_ASIO=ON \
        -DHPX_WITH_EXAMPLES=OFF \
        -DHPX_WITH_TESTS=OFF
    cmake --build "$HPX_BUILD" --parallel "$JOBS"
    cmake --install "$HPX_BUILD"
}

build_tracy() {
    if [ ! -d "$TRACY_SRC" ]; then
        git clone --branch "$TRACY_TAG" https://github.com/wolfpld/tracy.git \
            "$TRACY_SRC"
    fi
    mkdir -p "$TRACY_BIN"

    local tools=(capture csvexport)
    if [ "$BUILD_PROFILER" = ON ]; then
        tools+=(profiler)
    fi
    for tool in "${tools[@]}"; do
        local extra=()
        if [ "$tool" = profiler ] && [ -n "$PROFILER_CMAKE_ARGS" ]; then
            read -r -a extra <<<"$PROFILER_CMAKE_ARGS"
        fi
        cmake -S "$TRACY_SRC/$tool" -B "$TRACY_SRC/$tool/build" \
            -DCMAKE_BUILD_TYPE=Release "${extra[@]}"
        cmake --build "$TRACY_SRC/$tool/build" --parallel "$JOBS"
        cp "$TRACY_SRC/$tool/build/tracy-$tool" "$TRACY_BIN/"
    done
    echo "Tracy tools are in $TRACY_BIN"
}

build_examples() {
    cmake -S "$GUIDE_DIR/examples" -B "$EXAMPLES_BUILD" -G Ninja \
        -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
        -DCMAKE_PREFIX_PATH="$HPX_PREFIX"
    cmake --build "$EXAMPLES_BUILD" --parallel "$JOBS"
    echo "Examples are in $EXAMPLES_BUILD"
}

case "${1:-all}" in
hpx) build_hpx ;;
tracy) build_tracy ;;
examples) build_examples ;;
all)
    build_hpx
    build_tracy
    build_examples
    ;;
*)
    echo "usage: $0 [hpx|tracy|examples|all]" >&2
    exit 1
    ;;
esac
