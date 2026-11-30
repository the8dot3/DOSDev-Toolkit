#!/bin/sh
# Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE.
# A smoke test in real DOS: the built program run in DOSBox-X, on a
# virtual display, with keys typed by DOSBox-X's own AUTOTYPE. It runs
# the program three times, as KEYS (beside this file) says: once as from
# a DOS prompt, then twice as DOSDev's menu starts it (DOSDEV_BACK=1),
# each time opening a menu, changing to 80x50 and to a VESA size,
# opening a dialog, and leaving by one of the exits. After each run, DOS
# writes down the exit code (IF ERRORLEVEL) and the screen's size (a
# small program, SCRSIZE, built here), and this script checks them:
# code 0, 100 and 0, and 80x25 after every run. Also PROGRAM /CHECK.
#
#   sh tests/dos/dostest.sh PROGRAM.EXE          (or: make dos-test)
#
# What it needs, and where it looks (set these to use others):
#   DOS_IMAGE    a docker image with Xvfb and ImageMagick: dosdev-x
#   DOSBOX_X     a folder with bin/dosbox-x, mounted at /d in it:
#                $SCRATCH/pristine
#   DOSBOX_LIBS  DOSBox-X's own libraries (SDL), mounted at /s:
#                $SCRATCH/real/work/sdl-dest
#   CWSDPMI      CWSDPMI.EXE, the DPMI server DJGPP programs need:
#                $SCRATCH/real/payload/modules/djgpp/drive-e/BIN/CWSDPMI.EXE
#   CC           DJGPP's cross compiler, for SCRSIZE: i586-pc-msdosdjgpp-gcc
# where SCRATCH is DOSDev's build scratch folder of this environment,
# /tmp/claude-0/-home-user-DOSDev/db314bde-0947-54b3-8dbb-de6ffb551c7d/scratchpad.
# When one of them is missing, the test is skipped, saying which, and
# ends with 0: it can't fail for want of DOSBox-X. DOS gets five
# minutes. DOSTEST_SHOTS=FOLDER keeps a screenshot every 4 seconds there.
T="$(cd "$(dirname "$0")" && pwd)"
EXE="$1"
SCRATCH=/tmp/claude-0/-home-user-DOSDev/db314bde-0947-54b3-8dbb-de6ffb551c7d/scratchpad
: "${DOS_IMAGE:=dosdev-x}"
: "${DOSBOX_X:=$SCRATCH/pristine}"
: "${DOSBOX_LIBS:=$SCRATCH/real/work/sdl-dest}"
: "${CWSDPMI:=$SCRATCH/real/payload/modules/djgpp/drive-e/BIN/CWSDPMI.EXE}"
: "${CC:=i586-pc-msdosdjgpp-gcc}"

skip() { echo "dos-test: skipped: $1"; exit 0; }
[ -n "$EXE" ] && [ -f "$EXE" ] || { echo "dos-test: give the built program: sh tests/dos/dostest.sh PROGRAM.EXE" >&2; exit 2; }
command -v docker >/dev/null 2>&1 || skip "no docker (it runs DOSBox-X and Xvfb in the image $DOS_IMAGE)"
docker image inspect "$DOS_IMAGE" >/dev/null 2>&1 || skip "no docker image $DOS_IMAGE (DOS_IMAGE)"
[ -x "$DOSBOX_X/bin/dosbox-x" ] || skip "no DOSBox-X at $DOSBOX_X/bin/dosbox-x (DOSBOX_X)"
[ -d "$DOSBOX_LIBS" ] || skip "no DOSBox-X libraries at $DOSBOX_LIBS (DOSBOX_LIBS)"
[ -f "$CWSDPMI" ] || skip "no CWSDPMI.EXE at $CWSDPMI (CWSDPMI)"
command -v "$CC" >/dev/null 2>&1 || skip "no DJGPP cross compiler $CC (CC), for SCRSIZE"

W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
mkdir "$W/c"
cp "$EXE" "$W/c/PROGRAM.EXE"
cp "$CWSDPMI" "$W/c/CWSDPMI.EXE"
"$CC" -O2 -o "$W/c/SCRSIZE.EXE" -x c "$T/SCRSIZE.C" || { echo "dos-test: SCRSIZE didn't build" >&2; exit 1; }
. "$T/KEYS"                            # RUN1, RUN2, RUN3: the keys of each run

# The batch file DOS runs: each run, then its exit code and the screen's
# size written to R.TXT.
crlf() { sed 's/$/\r/'; }
{
    echo "@ECHO OFF"
    echo "PROGRAM.EXE /CHECK CHECK.TXT"
    echo "IF NOT ERRORLEVEL 1 ECHO check 0>>R.TXT"
    # One AUTOTYPE types the three runs' keys, a pause (each "," is
    # one more step) between them while DOS starts the next run:
    # DOSBox-X types only the first of several AUTOTYPEs in one batch.
    gap=", , , , , , , ,"
    echo "AUTOTYPE -w 6 -p 0.6 $RUN1 $gap $RUN2 $gap $RUN3"
    n=0
    for run in 1 2 3; do
        n=$((n + 1))
        if [ "$n" = 1 ]; then echo "SET DOSDEV_BACK="; else echo "SET DOSDEV_BACK=1"; fi
        echo "PROGRAM.EXE"
        echo "IF ERRORLEVEL 101 ECHO run$n other>>R.TXT"
        echo "IF ERRORLEVEL 101 GOTO SIZE$n"
        echo "IF ERRORLEVEL 100 ECHO run$n 100>>R.TXT"
        echo "IF NOT ERRORLEVEL 1 ECHO run$n 0>>R.TXT"
        echo ":SIZE$n"
        echo "SCRSIZE.EXE>>R.TXT"
    done
    echo "ECHO done>>R.TXT"
} | crlf > "$W/c/DOSTEST.BAT"

cat > "$W/run.sh" <<'EOF'
export HOME=/tmp LD_LIBRARY_PATH=/s/lib SDL_AUDIODRIVER=dummy DISPLAY=:9
Xvfb :9 -screen 0 1600x1200x24 >/dev/null 2>&1 &
sleep 2
/d/bin/dosbox-x -defaultconf -fastlaunch -nomenu -set "sdl output=surface" \
    -set "dosbox machine=svga_s3" -set "dos lfn=true" \
    -c "MOUNT C /w/c" -c "C:" -c "DOSTEST.BAT" -c "EXIT" > /w/dosbox.log 2>&1 </dev/null &
n=0
while [ $n -lt 300 ] && pgrep -x dosbox-x >/dev/null; do
    if [ -d /w/shots ] && [ $((n % 4)) = 0 ]; then
        xwd -root -display :9 | convert xwd:- -trim +repage /w/shots/$(printf %03d $n).png
    fi
    sleep 1; n=$((n + 1))
done
pkill -9 dosbox-x
EOF
[ -n "${DOSTEST_SHOTS:-}" ] && mkdir "$W/shots"
echo "dos-test: running $(basename "$EXE") in DOSBox-X (two or three minutes)"
docker run --rm -v "$DOSBOX_LIBS:/s:ro" -v "$DOSBOX_X:/d:ro" -v "$W:/w" "$DOS_IMAGE" sh /w/run.sh >/dev/null 2>&1
if [ -n "${DOSTEST_SHOTS:-}" ]; then mkdir -p "$DOSTEST_SHOTS" && cp "$W"/shots/*.png "$DOSTEST_SHOTS"/; fi

tr -d '\r' < "$W/c/R.TXT" > "$W/got" 2>/dev/null
cat > "$W/want" <<'EOF'
check 0
run1 0
screen 80x25
run2 100
screen 80x25
run3 0
screen 80x25
done
EOF
if cmp -s "$W/got" "$W/want" && [ -s "$W/c/CHECK.TXT" ]; then
    echo "dos-test: passed: /CHECK 0; from DOS, Exit: 0; from DOSDev, Exit to DOSDev: 100, Exit to DOS: 0; DOS at 80x25 after each"
    exit 0
fi
echo "dos-test: FAILED. DOS wrote:"
sed 's/^/    /' "$W/got"
echo "  and should have written:"
sed 's/^/    /' "$W/want"
exit 1
