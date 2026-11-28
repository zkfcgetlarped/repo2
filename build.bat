@echo off
REM Rob Run Cheat - build script
REM Requires: MinHook (download from https://github.com/TsudaKageyu/minhook)
REM   extract minhook to .\minhook\
REM Requires: MSVC (Visual Studio) or MinGW

REM --- Option 1: MSVC (Visual Studio Developer Command Prompt) ---
cl /LD /EHsc /O2 src\cheat.cpp minhook\src\hook.c minhook\src\trampoline.c minhook\src\hde\hde32.c minhook\src\hde\hde64.c /I minhook\include /link /out:robrun_cheat.dll
cl /EHsc /O2 src\inject.cpp /link /out:injector.exe

REM --- Option 2: MinGW (if installed) ---
REM g++ -shared -O2 -o robrun_cheat.dll src\cheat.cpp minhook/src/hook.c minhook/src/trampoline.c minhook/src/hde/hde32.c minhook/src/hde/hde64.c -I minhook/include -lpsapi
REM g++ -O2 -o injector.exe src/inject.cpp

echo Build complete. Files: robrun_cheat.dll, injector.exe
pause
