@ECHO OFF
REM HELLO and HELLOG, the examples of the DOSDev Toolkit (TK): built in
REM DOS with Open Watcom, 32-bit (DOS/4GW): BUILD\HELLOW.EXE and
REM BUILD\HELLOGW.EXE, where the Linux build (make watcom) puts them.
REM -cc C (wcl386 would take .C for C++); -wx every warning;
REM -D__WATCOM_LFN__ long file names (TKWATCOM.H says why every file
REM needs it). The objects go in BUILD\W and BUILD\WG.
IF NOT EXIST BUILD\NUL MKDIR BUILD
IF NOT EXIST BUILD\W\NUL MKDIR BUILD\W
IF NOT EXIST BUILD\WG\NUL MKDIR BUILD\WG
wcl386 -q -cc -bt=dos -l=dos4g -wx -d2 -D__WATCOM_LFN__ -I. -fo=BUILD\W\ -fe=BUILD\HELLOW.EXE EXAMPLES\HELLO.C TK*.C
wcl386 -q -cc -bt=dos -l=dos4g -wx -d2 -D__WATCOM_LFN__ -I. -ITKG -fo=BUILD\WG\ -fe=BUILD\HELLOGW.EXE EXAMPLES\HELLOG.C TKG\TKG*.C
