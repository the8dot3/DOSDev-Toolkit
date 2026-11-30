#!/bin/sh
# Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE.
# Copies this TK into the programs built on it, and tests them: for each
# checkout given (DS, DX ...), make tk-refresh TK=<this repository> there,
# then its make test. It commits nothing: look at each one's git diff,
# then commit there. It also prints what DOSDev's project templates need
# (DOSDev's own checkout does that: it is only listed here).
#   sh tools/spread.sh /path/to/dosdev-shell /path/to/dosdev-inspect ...
R="$(cd "$(dirname "$0")/.." && pwd)"
v="$(sed -n 's/^#define TK_VERSION "\(.*\)"/\1/p' "$R/TK.H")"
c="$(git -C "$R" rev-parse --short HEAD 2>/dev/null || echo unknown)"
if [ -n "$(git -C "$R" status --porcelain -- TK.H 'TK*.C' host 2>/dev/null)" ]; then
    echo "spread: TK's files have changes not committed here; tk/ will say so (commit them first)."
fi
[ $# -gt 0 ] || { echo "spread: give the checkouts to copy TK into: sh tools/spread.sh DIR ..." >&2; exit 2; }
bad=0
L="$(mktemp)"; trap 'rm -f "$L"' EXIT
for d in "$@"; do
    echo "== $d: TK $v ($c)"
    if [ ! -f "$d/Makefile" ] || ! grep -q '^tk-refresh:' "$d/Makefile"; then
        echo "   no Makefile with tk-refresh there: left alone"; bad=1; continue
    fi
    failed=0
    if (cd "$d" && make -s tk-refresh TK="$R" && make -s test TK="$R") > "$L" 2>&1; then
        echo "   tk/ refreshed, tests passed:"
    else
        echo "   FAILED:"; bad=1; failed=1
    fi
    if grep -qE 'passed|FAIL' "$L"; then grep -E 'passed|FAIL' "$L" | sed 's/^/   /'; fi
    [ "$failed" = 0 ] || { echo "   the last lines of what it said:"; tail -n 20 "$L" | sed 's/^/   | /'; }
    (cd "$d" && git status --short tk SHARED.md | sed 's/^/   changed: /')
done
echo
echo "DOSDev's project templates that carry TK (in DOSDev's checkout, by DOSDev's agent):"
echo "  program/share/project-templates/tk-blank/      TK.H, TK*.C"
echo "  program/share/project-templates/tut-notes-1/   TK.H, TK*.C (tests/test-tutorials.sh checks them against tk-blank's)"
echo "  program/share/project-templates/tut-notes-2/   TK.H, TK*.C"
echo "and the checksums tests/test-projects.sh checks for tk-blank (with the commit, $c, in tk-blank/template.ini)."
echo "The sums of this TK's files:"
(cd "$R" && sha256sum TK.H TK*.C | sed 's/^/  /')
exit $bad
