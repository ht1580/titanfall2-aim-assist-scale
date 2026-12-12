#include "hooks.hpp"
#include "controller_settings.hpp"

#include <bit>
#include <array>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>

extern "C" float TestAds(float inner, float outer);
extern "C" float TestFriction(float gain);
extern "C" void TestRotation(float* axes, const float* added);

extern "C" unsigned TestAccelerationGate(unsigned targetBlocksAcceleration);

void Check(bool value, const char* name)
{
    if (!value)
    {
        std::fprintf(stderr, "FAIL: %s\n", name);
        std::exit(1);
    }
}

bool Near(float a, float b) { return std::abs(a - b) < 0.000002f; }

void CheckConVarBounds()
{
    std::array<unsigned char, 0x80> variable{};
    auto readFloat = [&](const std::size_t offset)
    {
        float value;
        std::memcpy(&value, variable.data() + offset, sizeof(value));
        return value;
    };

    SetNativePercentageBounds(variable.data());
    Check(variable[0x60] == 1 && variable[0x68] == 1, "ConVar enables native lower and upper bounds");
    Check(readFloat(0x64) == 0 && readFloat(0x6c) == 100, "engine-side bounds are exactly [0,100]");
    Check(ClampPercentage(150) == 100 && ClampPercentage(-1) == 0, "old out-of-range input is normalized");
    Check(ClampPercentage(100.125f) == 100 && ClampPercentage(99.875f) == 99.875f, "boundary precision");
    Check(ClampPercentage(std::numeric_limits<float>::max()) == 100, "finite overflow prevention");
    Check(ClampPercentage(std::numeric_limits<float>::infinity()) == 100, "positive infinity");
    Check(ClampPercentage(-std::numeric_limits<float>::infinity()) == 0, "negative infinity");
    Check(ClampPercentage(std::numeric_limits<float>::quiet_NaN()) == 100, "NaN falls back to stock");
}

void CheckLiveSettings()
{
    using namespace controller;
    FrameSettings frame;
    Settings input{0, 100, 25, 0, 50, 100};
    auto refresh = [&] {
        return frame.Refresh([&](size_t i) { return input[i]; },
                             [&](size_t i, float value) { input[i] = value; });
    };
    refresh();
    Check(frame.effects == Effects{1, 1, 1, 1}, "fresh General 100 stays stock");
    Check(!refresh(), "identical frame requests no further writes");
    input[Rotation] = 75;
    Check(!refresh() && frame.values[Rotation] == 75, "inactive Detail edits are saved without publishing");
    input[Mode] = 1;
    Check(refresh() && frame.effects == Effects{.25f, .75f, .5f, 1}, "frame immediately switches to Detail");
    input[General] = 0;
    Check(!refresh() && frame.values[General] == 0, "General edit in Detail only updates preferences");
    input[Mode] = 0;
    Check(refresh() && frame.effects == Effects{}, "zero becomes effective on the same frame");
    input[General] = -5;
    Check(!refresh() && input[General] == 0, "invalid raw value still corrected when effect does not change");
    input[General] = 100;
    Check(refresh() && frame.effects == Effects{1, 1, 1, 1}, "returning to 100 restores all effects");
    input[General] = std::numeric_limits<float>::quiet_NaN();
    Check(!refresh() && input[General] == 100, "NaN corrected to stock with cached stock output");
    input = {1, 0, 250, 350, 175, 500};
    Check(!refresh() && frame.effects == Effects{1, 1, 1, 1} && input == Settings{1, 0, 100, 100, 100, 100},
          "every Detail field is corrected to 100 even with stock output");
}

void CheckStartupSettings()
{
    using namespace controller;
    Settings disk{0, 50, 50, 50, 0, 50};
    Settings live = kDefaults;
    live[General] = 100;
    const auto merged = MergeStartup(live, disk);
    Check(merged[General] == 100 && merged[Ads] == 0, "startup command wins per field");
    Check(ResolveEffects(merged) == Effects{1, 1, 1, 1}, "100 stays original despite saved detail");
    Check(MergeStartup(kDefaults, merged) == merged, "100 restores next launch");
    Check(MergeStartup(kDefaults, disk) == disk, "saved fields restored from defaults");
    live[Mode] = 1;
    live[Rotation] = 0;
    Check(ResolveEffects(MergeStartup(live, disk)) == Effects{.5f, 0, 0, .5f}, "early detail wins");
    live[General] = 999;
    Check(MergeStartup(live, disk)[General] == ValidateSetting(General, 999), "edition bounds");
}

int main()
{
    CheckStartupSettings();
    CheckLiveSettings();
    CheckConVarBounds();
    Check(StrengthFromPercentage(-20) == 0, "clamp low");
    Check(StrengthFromPercentage(120) == 1, "clamp high");
    Check(StrengthFromPercentage(50) == .5f, "default");
    Check(StrengthFromPercentage(std::numeric_limits<float>::quiet_NaN()) == 1, "NaN fallback");

    for (const float scale : {0.0f, .25f, .5f, .8f, 1.0f})
    {
        g_strength.store(scale);
        g_adsStrength.store(scale);
        g_rotationStrength.store(scale);
        g_turnSuppression.store(scale);
        Check(TestAccelerationGate(1) == (scale == 1.0f ? 1u : 0u),
              "partial suppression leaves the ramp available for output scaling");
        Check(TestAccelerationGate(0) == 0, "no target preserves turn acceleration");
        for (const float outer : {12.28f, 24.56f, 44.0f})
        {
            constexpr float inner = 11.0f;
            const float delta = TestAds(inner, outer);
            if (scale == 0)
                Check(delta == -999.0f, "zero skips ADS output path");
            else
            {
                Check(Near(delta, scale * (inner - outer)), "actual ADS stub scales radial difference");
                float ratio = 1, previous = outer;
                for (const float w : {.1f, .3f, .6f, 1.0f})
                {
                    const float next = outer + delta * w;
                    ratio *= next / previous;
                    previous = next;
                }
                Check(Near(1 - ratio, scale * (1 - inner / outer)), "telescoping ADS ratio");
            }
        }
        const float gain = TestFriction(.65f);
        Check(Near(gain, 1 - scale * (1 - .65f)), "friction scalar");
        float axes[] = {3.0f, -2.0f};
        const float added[] = {-.25f, .125f};
        TestRotation(axes, added);
        Check(Near(axes[0], 3.0f + scale * -.25f), "pitch rotation");
        Check(Near(axes[1], -2.0f + scale * .125f), "yaw rotation");
    }
    g_strength.store(1);
    const float gain = std::bit_cast<float>(0x80000000u);
    Check(std::bit_cast<unsigned>(TestFriction(gain)) == 0x80000000u, "100 percent preserves negative zero");
    g_rotationStrength.store(0);
    float axes[] = {gain, gain};
    const float added[] = {1, 2};
    TestRotation(axes, added);
    Check(std::bit_cast<unsigned>(axes[0]) == 0x80000000u, "0 percent skips pitch addition");
    Check(std::bit_cast<unsigned>(axes[1]) == 0x80000000u, "0 percent skips yaw addition");
    std::puts("PASS: scalar normalization, entry stubs, ADS model, endpoint bit patterns");
}
