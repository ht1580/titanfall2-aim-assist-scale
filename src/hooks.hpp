#pragma once
#include <atomic>
#include <cstdint>

#ifdef AIMASSIST_PERSONAL
inline constexpr float kMaxPercentage = 200.0f;
#else
inline constexpr float kMaxPercentage = 100.0f;
#endif

// Layout verified against the retail engine ConVar constructor and ClampValue.
// SetNativePercentageBounds requires a validated, mutable root ConVar.
void SetNativePercentageBounds(void* variable, float maximum = kMaxPercentage) noexcept;
float ClampPercentage(float percent) noexcept;
float StrengthFromPercentage(float percent) noexcept;

// MSVC x64 represents atomic<float> as one aligned, lock-free 32-bit value.
// MASM snapshots the bits with a single aligned load.
extern "C" {
extern std::atomic<float> g_strength;
extern std::atomic<float> g_adsStrength, g_rotationStrength, g_turnSuppression;
extern std::uintptr_t g_adsContinue, g_adsSkip, g_frictionContinue, g_rotationContinue;
void AdsHook();
void FrictionHook();
extern std::uintptr_t g_accelerationGateContinue, g_accelerationOutputContinue, g_accelerationNoPlayer;
void RotationHook();
void AccelerationGateHook();
void AccelerationOutputHook();
}
