# TK, the DOSDev Toolkit, built from Linux with a DJGPP cross compiler.
#   make          build/HELLO.EXE, the example, with TK's files compiled in
#   make test     the host tests: TK's own, the example's, and TKDOS.C's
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

all: $(OUT)/HELLO.EXE

$(OUT)/HELLO.EXE: examples/HELLO.C $(TK) TK.H
> mkdir -p $(OUT)
> $(CC) $(CFLAGS) -I. -o $@ -x c examples/HELLO.C $(TK)

test:
> sh tests/run.sh

clean:
> rm -rf $(OUT)

.PHONY: all test clean
