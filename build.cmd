@echo off
rem Builds duskswitch.exe with w64devkit: the one in tools\ if present, otherwise gcc from PATH.
setlocal
if exist "%~dp0tools\w64devkit\bin\gcc.exe" set "PATH=%~dp0tools\w64devkit\bin;%PATH%"
cd /d "%~dp0"
gcc -std=c11 -O2 -Wall -Wextra gen_icon.c -o gen_icon.exe -lm || exit /b 1
.\gen_icon.exe || exit /b 1
windres duskswitch.rc -O coff -o duskswitch.res || exit /b 1
rem -Wno-missing-field-initializers: cities.h leaves out the translations a city does not need
rem __USE_MINGW_ANSI_STDIO=0 uses the printf/scanf in Windows instead of linking MinGW's own (about 65 KB)
gcc -std=c11 -D__USE_MINGW_ANSI_STDIO=0 -O2 -s -Wall -Wextra -Wno-missing-field-initializers -municode -mwindows %* duskswitch.c duskswitch.res -o duskswitch.exe -static -lshell32 -ladvapi32 -luser32 -lgdi32 -lm || exit /b 1
del gen_icon.exe duskswitch.res
