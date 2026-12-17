#!/bin/sh
# Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE.
# TK's tests on Linux, under the address and undefined-behaviour
# sanitizers:
#   1. TKDOS.C type-checked against stand-ins for DJGPP's headers (stubs/);
#   2. TKDOS.C run against a pretend DOS (DOSMOCK.C), to check the order in
#      which it puts things back;
#   3. TK's own tests (TKTESTS.C), on the stand-in platform;
#   4. the example, HELLO.C, driven by scripted keys (HELLOT.C);
#   5. TKG's example, HELLOG.C, driven by scripted keys and mouse on
#      TKG's own pretend machine (TKGTESTS.C). TKGDOS.C is checked by
#      the cross compiler's warnings (make) and in DOS itself;
#   6. with Open Watcom's wcc386 on the PATH (and WATCOM set): every file
#      compiled by it, with every warning, as TKWATCOM.H makes them for it.
#      Any warning fails. Skipped, saying so, without it.
#   sh tests/run.sh      (or: make test)
set -e
T="$(cd "$(dirname "$0")" && pwd)"; R="$T/.."; W="$(mktemp -d)"
trap 'rm -rf "$W"' EXIT
CF="-x c -std=gnu99 -g -O1 -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=undefined"
# Out-of-memory is tested: the sanitizer must let malloc fail, not stop.
export ASAN_OPTIONS=allocator_may_return_null=1
LIB="$R/TKSCREEN.C $R/TKMAIN.C $R/TKMENU.C $R/TKDIALOG.C $R/TKFILES.C $R/TKINI.C"

gcc -x c -std=gnu99 -Wall -Wextra -fsyntax-only -I"$T/stubs" -I"$R" "$R/TKDOS.C"
echo "TKDOS.C: type-checked"

gcc $CF -I"$T/stubs" -I"$R" -o "$W/dostest" $LIB "$R/TKDOS.C" "$T/DOSMOCK.C"
(cd "$W" && ./dostest)

gcc $CF -I"$R" -I"$R/host" -o "$W/tktests" $LIB "$R/host/TKHOST.C" "$T/TKTESTS.C" -lm -Wno-missing-field-initializers
"$W/tktests" "$W/files"

# HELLO's tables leave out the fields they don't use, as C allows; -Wextra
# would say so for each. Its main is renamed, for HELLOT.C to call.
gcc $CF -Wno-missing-field-initializers -I"$R" -Dmain=hello_main -c -o "$W/hello.o" "$R/examples/HELLO.C"
gcc $CF -I"$R" -I"$R/host" -o "$W/hellot" $LIB "$R/host/TKHOST.C" "$T/HELLOT.C" -x none "$W/hello.o"
"$W/hellot" "$W/hello"

gcc $CF -Wno-missing-field-initializers -I"$R" -I"$R/tkg" -Dmain=hello_main -c -o "$W/hellog.o" "$R/examples/HELLOG.C"
gcc $CF -I"$R" -I"$R/tkg" -I"$R/host" -o "$W/tkgtests" "$R/tkg/TKG.C" "$R/host/TKGHOST.C" "$T/TKGTESTS.C" -x none "$W/hellog.o"
mkdir "$W/tkg" && (cd "$W/tkg" && ../tkgtests)

if command -v wcc386 >/dev/null 2>&1 && [ -n "$WATCOM" ]; then
    mkdir "$W/wat"
    for f in "$R"/TK*.C "$R"/tkg/TKG*.C "$R"/examples/HELLO*.C; do
        INCLUDE="$WATCOM/h" wcc386 -q -bt=dos -wx -D__WATCOM_LFN__ -I"$R" -I"$R/tkg" -fr -fo="$W/wat/x.obj" "$f" > "$W/wat/said" 2>&1 || true
        if [ -s "$W/wat/said" ] || [ ! -f "$W/wat/x.obj" ]; then
            cat "$W/wat/said"; echo "Open Watcom: $(basename "$f") FAILED"; exit 1
        fi
        rm -f "$W/wat/x.obj"
    done
    echo "Open Watcom: every file compiles with no warning"
else
    echo "Open Watcom: skipped (no wcc386 on the PATH, or WATCOM not set)"
fi
