#!/bin/sh
set -eu

root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
build=${SYSFS_HOST_BUILD:-$root/build-host}
cxx=${CXX:-g++}
cxxflags=${CXXFLAGS:-}

mkdir -p "$build"
# shellcheck disable=SC2086
"$cxx" -std=c++20 -Wall -Wextra -Werror -pedantic $cxxflags \
    -I"$root/src" "$root/src/sysfs_model.cpp" \
    "$root/tests/sysfs_model_test.cpp" -o "$build/sysfs-model-test"
"$build/sysfs-model-test"
echo "sysfs host unit: PASS"
