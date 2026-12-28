#!/bin/sh
set -eu

object=${1:?usage: check-imports.sh <sysfs.km>}
nm=${NM:-nm}
symbols=$("$nm" -u "$object" | awk 'NF { print $NF }')

for symbol in $symbols; do
    case "$symbol" in
        _ZN5astia*|_ZNK5astia*|memcpy|memmove|memset|strlen|strcmp|_Znwm|_Znwm*|_ZdlPv|_ZdlPvm|_ZSt7nothrow*)
            ;;
        *)
            echo "unexpected module import: $symbol" >&2
            exit 1
            ;;
    esac
done

echo "sysfs imports: PASS"
