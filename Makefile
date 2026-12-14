# TK, the DOSDev Toolkit, built from Linux with a DJGPP cross compiler.
#   make          build/HELLO.EXE, the example, with TK's files compiled in,
#                 and build/HELLOG.EXE, the example for TKG (graphics)
#   make test     the host tests: TK's own, the example's, and TKDOS.C's
#   make dos-test HELLO.EXE in real DOS (DOSBox-X): menus, sizes, a dialog,
#                 both exits and their codes (tests/dos/dostest.sh says
#                 what it needs; skipped, saying why, without it)
#   make release  checks the version is the same everywhere, runs the
#                 tests, makes dist/ (TK's files, with checksums) and
#                 prints the git commands to commit and tag it
#   make clean    removes the output folder
# The compiler is found on PATH; name another with CC=. The output folder
# is OUT (build by default). There is no library file: a program compiles
# TK's .C files in with its own, as below. GCC takes .C for C++, so -x c
# says the sources are C.
.RECIPEPREFIX = >
CC     = i586-pc-msdosdjgpp-gcc
CFLAGS = -Wall -O2 -g
OUT    = build
TK     = TKSCREEN.C TKMAIN.C TKMENU.C TKDIALOG.C TKFILES.C TKINI.C TKDOS.C

# TKG, for graphics screens, is in its own folder, so that TK*.C still
# means the text toolkit's files. A TKG program needs these and TK.H.
TKG    = tkg/TKG.C tkg/TKGDOS.C

all: $(OUT)/HELLO.EXE $(OUT)/HELLOG.EXE

$(OUT)/HELLOG.EXE: examples/HELLOG.C $(TKG) tkg/TKG.H TK.H
> mkdir -p $(OUT)
> $(CC) $(CFLAGS) -Wextra -I. -Itkg -o $@ -x c examples/HELLOG.C $(TKG)

$(OUT)/HELLO.EXE: examples/HELLO.C $(TK) TK.H
> mkdir -p $(OUT)
> $(CC) $(CFLAGS) -I. -o $@ -x c examples/HELLO.C $(TK)

test:
> sh tests/run.sh

dos-test: $(OUT)/HELLO.EXE
> sh tests/dos/dostest.sh $(OUT)/HELLO.EXE

release: all
> sh tools/release.sh $(OUT)

clean:
> rm -rf $(OUT)

.PHONY: all test dos-test release clean
