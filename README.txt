Rob Run Cheat - Build & Usage
============================

1. Download MinHook: https://github.com/TsudaKageyu/minhook
   Extract to .\minhook\ (so minhook\include\MinHook.h exists)

2. Open "Developer Command Prompt for VS" (or install MinGW)
   Run: build.bat
   Output: robrun_cheat.dll, injector.exe

3. Launch Rob Run on Steam

4. Run injector.exe (as Administrator)
   It will find RobRun.exe and inject robrun_cheat.dll

5. Hotkeys (in-game):
   F1 - Toggle God Mode (no damage)
   F2 - Toggle Speed Hack
   F3 - Cycle Speed Multiplier (1x -> 10x)
   END - Unload

Notes:
- Money/coins are likely server-authoritative; client-side patching may not persist.
- Offsets are from Il2CppInspector dump (GameAssembly.dll base). If the game updates, offsets change - re-dump and update offsets.h.
- Anti-cheat: EAC is present (EosAntiCheatModel). This cheat does not bypass EAC - use at your own risk on a throwaway account.
