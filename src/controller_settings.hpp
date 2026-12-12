#pragma once

#include "hooks.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace controller
{
enum Setting { Mode, General, Friction, Rotation, Ads, Turn, Count };
using Settings = std::array<float, Count>;
inline constexpr std::array<const char*, Count> kCvars{
    "aimassist_mode", "aimassist_strength_pct", "aimassist_friction_pct",
    "aimassist_rotation_pct", "aimassist_ads_pct", "aimassist_turn_suppression_pct"};

inline float SettingMaximum(std::size_t slot)
{
    if (slot == Mode)
        return 1.0f;
    return slot == Turn ? 100.0f : kMaxPercentage;
}

inline float ValidateSetting(std::size_t slot, const float value)
{
    if (slot == Mode)
        return value == 1.0f ? 1.0f : 0.0f;
    return std::min(ClampPercentage(value), SettingMaximum(slot));
}

struct Effects
{
    float friction{}, rotation{}, ads{}, turn{};
    bool operator==(const Effects&) const = default;
};

inline Effects ResolveEffects(const Settings& validated)
{
    if (validated[Mode] != 1.0f)
    {
        const float general = validated[General] / 100.0f;
        return {general, general, general, std::min(1.0f, general)};
    }
    return {validated[Friction] / 100.0f, validated[Rotation] / 100.0f,
            validated[Ads] / 100.0f, std::min(1.0f, validated[Turn] / 100.0f)};
}

// Owned by the launcher's frame thread. Only the four published atomics are
// read from input code. Zero-initialization is the validated all-zero state.
struct FrameSettings
{
    Settings values{};
    Effects effects{};

    template<class Read, class Correct>
    bool Refresh(Read read, Correct correct)
    {
        bool changed = false;
        for (std::size_t i = 0; i < values.size(); ++i)
        {
            const float raw = read(i);
            if (raw == values[i])
                continue;
            const float value = ValidateSetting(i, raw);
            if (raw != value)
                correct(i, value);
            changed |= value != values[i];
            values[i] = value;
        }
        if (!changed)
            return false;
        const auto next = ResolveEffects(values);
        if (next == effects)
            return false;
        effects = next;
        return true;
    }
};
}
