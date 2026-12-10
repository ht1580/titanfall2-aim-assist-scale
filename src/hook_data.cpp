#include "hooks.hpp"

#include <cmath>
#include <cstring>

static_assert(sizeof(std::atomic<float>) == sizeof(float));
static_assert(alignof(std::atomic<float>) >= 4 && std::atomic<float>::is_always_lock_free);

extern "C" {
std::uintptr_t g_accelerationGateContinue = 0;
alignas(4) std::atomic<float> g_strength{1.0f};
std::uintptr_t g_adsContinue = 0, g_adsSkip = 0, g_frictionContinue = 0, g_rotationContinue = 0;
}

void SetNativePercentageBounds(void* variable) noexcept
{
    auto* bytes = static_cast<unsigned char*>(variable);
    constexpr float minimum = 0.0f, maximum = 100.0f;
    std::memcpy(bytes + 0x64, &minimum, sizeof(minimum));
    std::memcpy(bytes + 0x6c, &maximum, sizeof(maximum));
    bytes[0x60] = 1;
    bytes[0x68] = 1;
}

float ClampPercentage(const float percent) noexcept
{
    if (std::isnan(percent) || percent >= 100.0f)
        return 100.0f;
    if (percent <= 0.0f)
        return 0.0f;
    return percent;
}

float StrengthFromPercentage(const float percent) noexcept
{
    return ClampPercentage(percent) / 100.0f;
}
