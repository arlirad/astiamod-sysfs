#!/bin/sh
set -eu

manifest=${1:-sysfs/module.yaml}
test "$(sed -n 's/^name: //p' "$manifest")" = sysfs
test "$(sed -n 's/^load: //p' "$manifest")" = sysfs.km
test "$(sed -n 's/^autoload: //p' "$manifest")" = false
grep -qx '  - fs:sysfs' "$manifest"
echo "sysfs manifest: PASS"
