#pragma once
#include <atomic>
#include <cstdint>

// Layout verified against the retail engine ConVar constructor and ClampValue.
// SetNativePercentageBounds requires a validated, mutable root ConVar.
void SetNativePercentageBounds(void* variable) noexcept;
float ClampPercentage(float percent) noexcept;
float StrengthFromPercentage(float percent) noexcept;

// MSVC x64 represents atomic<float> as one aligned, lock-free 32-bit value.
// MASM snapshots the bits with a single aligned load.
extern "C" {
extern std::atomic<float> g_strength;
extern std::uintptr_t g_adsContinue, g_adsSkip, g_frictionContinue, g_rotationContinue;
void AdsHook();
void FrictionHook();
extern std::uintptr_t g_accelerationGateContinue;
void RotationHook();
void AccelerationGateHook();
}
