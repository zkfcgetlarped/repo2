#pragma once
#include <cstdint>

namespace off {
    constexpr uintptr_t HealthModel_Damage     = 0x4964850;
    constexpr uintptr_t HealthModel_SetHealth  = 0x49649C0;
    constexpr uintptr_t HealthModel_Heal      = 0x4964900;
    constexpr uintptr_t CharacterSpeedModel_Get = 0x497CA70;
    constexpr uintptr_t LocalPlayerPtr         = 0x0;
    constexpr uintptr_t CameraPtr              = 0x0;
    constexpr uintptr_t ViewMatrix             = 0x0;
    constexpr uintptr_t EntityList             = 0x0;
    constexpr uintptr_t EntityCount            = 0x0;
    constexpr uintptr_t BoneArray              = 0x0;
    constexpr int       HeadBoneIndex          = 8;
}
