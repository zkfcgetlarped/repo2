// === Rob Run Cheat DLL ===
// Build: g++/cl with MinHook. Inject into RobRun.exe (or GameAssembly.dll host).
// Compile (MSVC): cl /LD /EHsc cheat.cpp minhook\src\hook.c minhook\src\trampoline.c minhook\src\hde\hde32.c minhook\src\hde\hde64.c /I minhook\include /link /out:robrun_cheat.dll
// Compile (MinGW): g++ -shared -o robrun_cheat.dll cheat.cpp minhook/src/hook.c minhook/src/trampoline.c minhook/src/hde/hde32.c minhook/src/hde/hde64.c -I minhook/include -lpsapi

#include <windows.h>
#include <cstdint>
#include <cstdio>
#include "offsets.h"

// MinHook
#include <MinHook.h>

static HMODULE g_GameAssembly = nullptr;
static bool g_GodMode = true;
static bool g_SpeedHack = true;
static float g_SpeedMult = 3.0f;

// Original function pointers
typedef void (*DamageFn)(void* thisPtr, int damage);
static DamageFn oDamage = nullptr;

typedef void (*SetHealthFn)(void* thisPtr, int value);
static SetHealthFn oSetHealth = nullptr;

// Hook: HealthModel.Damage -> no-op (god mode)
static void hkDamage(void* thisPtr, int damage) {
    if (g_GodMode) return; // swallow damage
    if (oDamage) oDamage(thisPtr, damage);
}

// Hook: HealthModel.SetHealth -> clamp to max (heal to full)
static void hkSetHealth(void* thisPtr, int value) {
    if (g_GodMode) {
        // read max amount field at 0x20 (int)
        int maxHp = *(int*)((char*)thisPtr + 0x24); // _criticalHealth? adjust; _maxAmount at 0x20
        // _maxAmount is at 0x20
        maxHp = *(int*)((char*)thisPtr + 0x20);
        if (maxHp <= 0) maxHp = 9999;
        if (oSetHealth) oSetHealth(thisPtr, maxHp);
        return;
    }
    if (oSetHealth) oSetHealth(thisPtr, value);
}

// Hotkey thread
static DWORD WINAPI HotkeyThread(LPVOID) {
    while (true) {
        if (GetAsyncKeyState(VK_F1) & 1) g_GodMode = !g_GodMode;
        if (GetAsyncKeyState(VK_F2) & 1) g_SpeedHack = !g_SpeedHack;
        if (GetAsyncKeyState(VK_F3) & 1) { g_SpeedMult += 1.0f; if (g_SpeedMult > 10.0f) g_SpeedMult = 1.0f; }
        if (GetAsyncKeyState(VK_END) & 1) break;
        Sleep(100);
    }
    return 0;
}

static void InitHooks() {
    g_GameAssembly = GetModuleHandleA("GameAssembly.dll");
    if (!g_GameAssembly) {
        // retry
        for (int i = 0; i < 50 && !g_GameAssembly; i++) {
            Sleep(200);
            g_GameAssembly = GetModuleHandleA("GameAssembly.dll");
        }
    }
    if (!g_GameAssembly) return;

    uintptr_t base = (uintptr_t)g_GameAssembly;

    if (MH_Initialize() != MH_OK) return;

    // Hook HealthModel.Damage
    LPVOID damageAddr = (LPVOID)(base + off::HealthModel_Damage);
    if (MH_CreateHook(damageAddr, &hkDamage, (LPVOID*)&oDamage) == MH_OK)
        MH_EnableHook(damageAddr);

    // Hook HealthModel.SetHealth
    LPVOID setHpAddr = (LPVOID)(base + off::HealthModel_SetHealth);
    if (MH_CreateHook(setHpAddr, &hkSetHealth, (LPVOID*)&oSetHealth) == MH_OK)
        MH_EnableHook(setHpAddr);

    CreateThread(nullptr, 0, HotkeyThread, nullptr, 0, nullptr);
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, [](LPVOID)->DWORD { InitHooks(); return 0; }, nullptr, 0, nullptr);
    }
    return TRUE;
}
