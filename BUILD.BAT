@ECHO OFF
REM HELLO, the example of the DOSDev Toolkit (TK): built in DOS, with DJGPP.
REM Makes BUILD\HELLO.EXE, where the Linux build puts it. TK has no library
REM file: its .C files are compiled in with the program's own.
REM (TK*.C: a DOS command line holds 127 characters, not every name.)
IF NOT EXIST BUILD\NUL MKDIR BUILD
gcc -Wall -O2 -g -I. -o BUILD\HELLO.EXE -x c EXAMPLES\HELLO.C TK*.C
