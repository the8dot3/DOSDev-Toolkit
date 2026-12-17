#!/bin/sh
# Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE.
# make release: checks that the version is the same in TK.H (TK_VERSION),
# README.md's title and CHANGELOG.md's first entry, runs the host tests,
# makes dist/tk-VERSION.tar.gz (TK's files, the stand-in, the example,
# the tests and tools the Makefile runs, the docs and LICENSE; names sorted, owners and times fixed, so the same
# files make the same archive) and dist/SHA256SUMS, and prints the git
# commands to commit and tag it. It commits, tags and pushes nothing.
#   sh tools/release.sh [OUT]      (OUT: where make built HELLO.EXE)
set -e
R="$(cd "$(dirname "$0")/.." && pwd)"; cd "$R"
OUT="${1:-build}"
v="$(sed -n 's/^#define TK_VERSION "\(.*\)"/\1/p' TK.H)"
readme="$(sed -n '1s/^# TK, the DOSDev Toolkit \(.*\)$/\1/p' README.md)"
news="$(sed -n 's/^## \([0-9.]*\) .*/\1/p' CHANGELOG.md | head -n 1)"
bad=0
[ "$readme" = "$v" ] || { echo "release: README.md's title says $readme, TK.H $v"; bad=1; }
[ "$news" = "$v" ] || { echo "release: CHANGELOG.md's first entry is $news, TK.H $v"; bad=1; }
[ "$bad" = 0 ] || exit 1
echo "release: version $v, the same in TK.H, README.md and CHANGELOG.md"
sh tests/run.sh
[ -f "$OUT/HELLO.EXE" ] && [ -f "$OUT/HELLOG.EXE" ] || { echo "release: no $OUT/HELLO.EXE or HELLOG.EXE (make builds it)"; exit 1; }
date="$(sed -n 's/^## [0-9.]* (\(.*\))$/\1/p' CHANGELOG.md | head -n 1)"
mkdir -p dist
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
mkdir "$W/tk-$v"
cp -p TK.H TKWATCOM.H TK*.C BUILDW.BAT LICENSE README.md CHANGELOG.md TOUR.md MIGRATE.md SHARED.md Makefile BUILD.BAT "$W/tk-$v/"
mkdir "$W/tk-$v/host" "$W/tk-$v/examples"
cp host/TKHOST.C host/TKTEST.H "$W/tk-$v/host/"
cp examples/HELLO.C "$OUT/HELLO.EXE" "$W/tk-$v/examples/"
mkdir "$W/tk-$v/tkg"
cp -p tkg/TKG.H tkg/TKG.C tkg/TKGDOS.C tkg/README.md "$W/tk-$v/tkg/"
cp host/TKGHOST.C host/TKGHOST.H "$W/tk-$v/host/"
cp examples/HELLOG.C "$OUT/HELLOG.EXE" "$W/tk-$v/examples/"
cp -pR tests tools "$W/tk-$v/"        # so that the Makefile's targets run there too
(cd "$W" && find "tk-$v" | LC_ALL=C sort > list &&
 tar --no-recursion --format=ustar --owner=0 --group=0 --numeric-owner --mtime="${date:-2026-01-01} 00:00:00 UTC" \
     -cf - -T list | gzip -n -9 > "tk-$v.tar.gz")
cp "$W/tk-$v.tar.gz" dist/
(cd dist && sha256sum "tk-$v.tar.gz" > SHA256SUMS)
echo "release: dist/tk-$v.tar.gz made; dist/SHA256SUMS:"
cat dist/SHA256SUMS
echo
echo "To commit and tag it (nothing is pushed or tagged here):"
echo "  git add dist && git commit -m \"TK $v, built: dist/\""
echo "  git tag -a v$v -m \"TK $v\""
echo "  git push && git push --tags"
