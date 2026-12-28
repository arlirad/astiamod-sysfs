#!/bin/sh
set -eu

root=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
kernel=${ASTIA_KERNEL_SOURCE_DIR:-$root/../astiakrn}
cxx=${CXX:-clang++}
ld=${LD:-ld.lld}
out=${SYSFS_BUILD:-$root/build}
arch=${ASTIA_ARCH:-x86_64}

if [ ! -f "$kernel/include/astia/module.hpp" ] ||
   [ ! -f "$kernel/include/astia/sysvars.hpp" ]; then
    echo "Astia kernel source missing public module/sysvars headers: $kernel" >&2
    exit 1
fi

if ! command -v "$ld" >/dev/null 2>&1; then
    echo "linker not found: $ld" >&2
    exit 1
fi

mkdir -p "$out/obj"

compile() {
    "$cxx" -std=c++20 -O2 \
        -ffreestanding -fno-builtin -fno-pic -fno-pie \
        -fno-exceptions -fno-rtti -fno-threadsafe-statics \
        -fno-stack-protector -fno-omit-frame-pointer \
        -mno-red-zone -mcmodel=large -mno-sse -mno-mmx -mgeneral-regs-only \
        -fno-asynchronous-unwind-tables -fno-use-cxa-atexit \
        -DASTIA_MODULE_ET_REL=1 \
        -Wall -Wextra -Werror -pedantic \
        -I"$kernel/include" -I"$kernel/include/arch/$arch" \
        -I"$root/src" \
        "$@"
}

objects=
for source in "$root"/src/sysfs_model.cpp "$root"/src/sysfs.cpp "$root"/src/module_main.cpp; do
    object=$out/obj/$(basename "$source" .cpp).o
    compile -c "$source" -o "$object"
    objects="$objects $object"
done

# shellcheck disable=SC2086
"$ld" -r $objects -o "$out/sysfs.km"
sh "$root/tests/check-imports.sh" "$out/sysfs.km"

echo "built sysfs module: $out/sysfs.km"
