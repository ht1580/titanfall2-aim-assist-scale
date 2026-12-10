#include "hooks.hpp"

#include <cmath>

static_assert(sizeof(std::atomic<float>) == sizeof(float));
static_assert(alignof(std::atomic<float>) >= 4 && std::atomic<float>::is_always_lock_free);

extern "C" {
std::uintptr_t g_accelerationGateContinue = 0;
alignas(4) std::atomic<float> g_strength{1.0f};
std::uintptr_t g_adsContinue = 0, g_adsSkip = 0, g_frictionContinue = 0, g_rotationContinue = 0;
}

float StrengthFromPercentage(const float percent) noexcept
{
    if (!std::isfinite(percent) || percent >= 100.0f)
        return 1.0f;
    if (percent <= 0.0f)
        return 0.0f;
    return percent / 100.0f;
}
