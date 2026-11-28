#pragma once
#include <cstdint>

// Rob Run (il2cpp / Unity) - offsets from Il2CppInspector dump
// Module: GameAssembly.dll  (base resolved at runtime)
// All values are RVAs (subtract 0x180000000 from the dump VAs)

namespace off {
    // HealthModel
    constexpr uintptr_t HealthModel_Damage     = 0x4964850;  // 0x184964850
    constexpr uintptr_t HealthModel_SetHealth  = 0x49649C0;  // 0x1849649C0
    constexpr uintptr_t HealthModel_Heal      = 0x4964900;  // 0x184964900
    constexpr uintptr_t HealthModel_Amount    = 0x10;        // field offset in HealthModel (IPrimitiveData<int>)

    // CharacterSpeed / CharacterSpeedModel
    constexpr uintptr_t CharacterSpeedModel_Get = 0x497CA70; // 0x18497CA70

    // CheatSprintSpeedMessage constructor (bool)
    constexpr uintptr_t CheatSprintSpeedMsg_ctor = 0x4A019E0; // 0x184A019E0

    // Player / Character movement - hook ApplyInputSystem or movement
    // Add more as needed from the dump
}
