#!/bin/bash
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/../armv6-toolchain/armv6.sh"
cc6 "$HERE/it_pushalert.c" "$HERE/it_pushalert.o"
link6 -dylib "$HERE/it_pushalert.dylib" "$HERE/it_pushalert.o" -undefined dynamic_lookup \
    -install_name /usr/local/lib/it_pushalert.dylib
rm -f "$HERE/it_pushalert.o"
"${LDID:-ldid}" -S "$HERE/it_pushalert.dylib"
