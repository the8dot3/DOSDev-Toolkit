@ECHO OFF
REM HELLO, the example of the DOSDev Toolkit (TK): built in DOS, with DJGPP.
REM (BUILDW.BAT builds the same two with Open Watcom.)
REM Makes BUILD\HELLO.EXE, where the Linux build puts it. TK has no library
REM file: its .C files are compiled in with the program's own.
REM (TK*.C: a DOS command line holds 127 characters, not every name.)
REM Then BUILD\HELLOG.EXE, the example of TKG, the toolkit for graphics
REM screens, whose files are in the folder TKG.
IF NOT EXIST BUILD\NUL MKDIR BUILD
gcc -Wall -O2 -g -I. -o BUILD\HELLO.EXE -x c EXAMPLES\HELLO.C TK*.C
gcc -Wall -O2 -g -I. -ITKG -o BUILD\HELLOG.EXE -x c EXAMPLES\HELLOG.C TKG\TKG*.C
