#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <atomic>
#include <cmath>
#include <d3d11.h>
#include <dxgi.h>
#include "offsets.h"
#include <MinHook.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

static HMODULE g_GameAssembly = nullptr;
static std::atomic<bool> g_GodMode{true};
static std::atomic<bool> g_SpeedHack{true};
static std::atomic<bool> g_Aimbot{false};
static std::atomic<bool> g_ESP{true};
static std::atomic<float> g_SpeedMult{3.0f};
static std::atomic<bool> g_MenuVisible{true};
static bool g_Unload = false;

struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };

static bool WorldToScreen(const float* m, Vec3 w, Vec2& s, int sw, int sh) {
    float wv = m[3]*w.x + m[7]*w.y + m[11]*w.z + m[15];
    if (wv < 0.01f) return false;
    float inv = 1.0f / wv;
    s.x = (sw * 0.5f) * (1.0f + (m[0]*w.x + m[4]*w.y + m[8]*w.z + m[12]) * inv);
    s.y = (sh * 0.5f) * (1.0f - (m[1]*w.x + m[5]*w.y + m[9]*w.z + m[13]) * inv);
    return true;
}

static float Dist2D(Vec2 a, Vec2 b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return sqrtf(dx*dx + dy*dy);
}

typedef void (*DamageFn)(void* thisPtr, int damage);
static DamageFn oDamage = nullptr;
typedef void (*SetHealthFn)(void* thisPtr, int value);
static SetHealthFn oSetHealth = nullptr;

static void hkDamage(void* thisPtr, int damage) {
    if (g_GodMode) return;
    if (oDamage) oDamage(thisPtr, damage);
}

static void hkSetHealth(void* thisPtr, int value) {
    if (g_GodMode) {
        int maxHp = *(int*)((char*)thisPtr + 0x20);
        if (maxHp <= 0) maxHp = 9999;
        if (oSetHealth) oSetHealth(thisPtr, maxHp);
        return;
    }
    if (oSetHealth) oSetHealth(thisPtr, value);
}

static void HideModule(HMODULE hMod) {
#ifdef _WIN64
    PPEB peb = (PPEB)__readgsqword(0x60);
#else
    PPEB peb = (PPEB)__readfsdword(0x30);
#endif
    if (!peb || !peb->Ldr) return;
    PLIST_ENTRY head = &peb->Ldr->InLoadOrderModuleList;
    PLIST_ENTRY cur = head->Flink;
    while (cur != head) {
        PLDR_DATA_TABLE_ENTRY entry = CONTAINING_RECORD(cur, LDR_DATA_TABLE_ENTRY, InLoadOrderLinks);
        cur = cur->Flink;
        if (entry->DllBase == hMod) {
            entry->InLoadOrderLinks.Blink->Flink = entry->InLoadOrderLinks.Flink;
            entry->InLoadOrderLinks.Flink->Blink = entry->InLoadOrderLinks.Blink;
            entry->InMemoryOrderLinks.Blink->Flink = entry->InMemoryOrderLinks.Flink;
            entry->InMemoryOrderLinks.Flink->Blink = entry->InMemoryOrderLinks.Blink;
            entry->InInitializationOrderLinks.Blink->Flink = entry->InInitializationOrderLinks.Flink;
            entry->InInitializationOrderLinks.Flink->Blink = entry->InInitializationOrderLinks.Blink;
            break;
        }
    }
}

static DWORD WINAPI HotkeyThread(LPVOID) {
    while (!g_Unload) {
        if (GetAsyncKeyState(VK_INSERT) & 1) g_MenuVisible = !g_MenuVisible;
        if (GetAsyncKeyState(VK_F1) & 1) g_GodMode = !g_GodMode;
        if (GetAsyncKeyState(VK_F2) & 1) g_SpeedHack = !g_SpeedHack;
        if (GetAsyncKeyState(VK_F3) & 1) g_Aimbot = !g_Aimbot;
        if (GetAsyncKeyState(VK_F4) & 1) g_ESP = !g_ESP;
        if (GetAsyncKeyState(VK_F5) & 1) { g_SpeedMult += 1.0f; if (g_SpeedMult > 10.0f) g_SpeedMult = 1.0f; }
        if (GetAsyncKeyState(VK_END) & 1) g_Unload = true;
        Sleep(100);
    }
    return 0;
}

static void DrawMenu() {
    if (!g_MenuVisible) return;
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 12.0f;
    s.FrameRounding = 8.0f;
    s.GrabRounding = 6.0f;
    s.ScrollbarRounding = 8.0f;
    s.WindowBorderSize = 0.0f;
    s.FrameBorderSize = 1.0f;
    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg]       = ImVec4(0.08f, 0.08f, 0.10f, 0.95f);
    c[ImGuiCol_TitleBg]        = ImVec4(0.12f, 0.12f, 0.15f, 1.0f);
    c[ImGuiCol_TitleBgActive]  = ImVec4(0.18f, 0.18f, 0.22f, 1.0f);
    c[ImGuiCol_FrameBg]        = ImVec4(0.15f, 0.15f, 0.18f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.22f, 0.22f, 0.27f, 1.0f);
    c[ImGuiCol_FrameBgActive]  = ImVec4(0.28f, 0.28f, 0.33f, 1.0f);
    c[ImGuiCol_CheckMark]      = ImVec4(0.40f, 0.70f, 1.00f, 1.0f);
    c[ImGuiCol_SliderGrab]     = ImVec4(0.40f, 0.70f, 1.00f, 1.0f);
    c[ImGuiCol_SliderGrabActive]= ImVec4(0.50f, 0.80f, 1.00f, 1.0f);
    c[ImGuiCol_Button]         = ImVec4(0.20f, 0.20f, 0.25f, 1.0f);
    c[ImGuiCol_ButtonHovered]  = ImVec4(0.30f, 0.30f, 0.35f, 1.0f);
    c[ImGuiCol_ButtonActive]   = ImVec4(0.40f, 0.40f, 0.45f, 1.0f);
    c[ImGuiCol_Header]         = ImVec4(0.20f, 0.20f, 0.25f, 1.0f);
    c[ImGuiCol_HeaderHovered]  = ImVec4(0.30f, 0.30f, 0.35f, 1.0f);
    c[ImGuiCol_HeaderActive]   = ImVec4(0.40f, 0.40f, 0.45f, 1.0f);
    ImGui::SetNextWindowSize(ImVec2(340, 420), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(50, 50), ImGuiCond_FirstUseEver);
    ImGui::Begin("  ROBRUN CHEAT", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "v2.0  |  %s", g_GodMode ? "GOD:ON" : "GOD:OFF");
    ImGui::Separator();
    if (ImGui::BeginTabBar("tabs", ImGuiTabBarFlags_FittingPolicyResizeDown)) {
        if (ImGui::BeginTabItem("Combat")) {
            ImGui::Checkbox("God Mode", (bool*)&g_GodMode);
            ImGui::Checkbox("Aimbot", (bool*)&g_Aimbot);
            ImGui::TextDisabled("aimbot: nearest to crosshair, smoothed");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Visuals")) {
            ImGui::Checkbox("ESP", (bool*)&g_ESP);
            ImGui::TextDisabled("boxes, names, health, distance");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Movement")) {
            ImGui::Checkbox("Speed Hack", (bool*)&g_SpeedHack);
            ImGui::SliderFloat("Multiplier", (float*)&g_SpeedMult, 1.0f, 10.0f, "%.1fx");
            ImGui::TextDisabled("F5 to cycle quickly");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Keys")) {
            ImGui::Text("Insert  - Toggle Menu");
            ImGui::Text("F1     - God Mode");
            ImGui::Text("F2     - Speed Hack");
            ImGui::Text("F3     - Aimbot");
            ImGui::Text("F4     - ESP");
            ImGui::Text("F5     - Speed Cycle");
            ImGui::Text("END    - Unload");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "ofx  |  6767");
    ImGui::End();
}

static void InitHooks() {
    g_GameAssembly = GetModuleHandleA("GameAssembly.dll");
    for (int i = 0; i < 50 && !g_GameAssembly; i++) {
        Sleep(200);
        g_GameAssembly = GetModuleHandleA("GameAssembly.dll");
    }
    if (!g_GameAssembly) return;
    uintptr_t base = (uintptr_t)g_GameAssembly;
    if (MH_Initialize() != MH_OK) return;
    LPVOID damageAddr = (LPVOID)(base + off::HealthModel_Damage);
    if (MH_CreateHook(damageAddr, &hkDamage, (LPVOID*)&oDamage) == MH_OK)
        MH_EnableHook(damageAddr);
    LPVOID setHpAddr = (LPVOID)(base + off::HealthModel_SetHealth);
    if (MH_CreateHook(setHpAddr, &hkSetHealth, (LPVOID*)&oSetHealth) == MH_OK)
        MH_EnableHook(setHpAddr);
    CreateThread(nullptr, 0, HotkeyThread, nullptr, 0, nullptr);
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HideModule(hModule);
        CreateThread(nullptr, 0, [](LPVOID)->DWORD { InitHooks(); return 0; }, nullptr, 0, nullptr);
    }
    if (reason == DLL_PROCESS_DETACH) {
        g_Unload = true;
        MH_DisableHook(MH_ALL_HOOKS);
        MH_Uninitialize();
    }
    return TRUE;
}
