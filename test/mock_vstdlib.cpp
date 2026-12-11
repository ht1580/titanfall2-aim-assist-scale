#include <cstring>

namespace
{
using Slot = void* (*)(const void*, const char*);
struct MockCvar
{
    Slot* vtable;
};

constexpr const char* names[]{
    "aimassist_mode", "aimassist_strength_pct", "aimassist_friction_pct",
    "aimassist_rotation_pct", "aimassist_ads_pct", "aimassist_turn_suppression_pct"};
alignas(8) unsigned char variables[6][0x80]{};
bool registered, factoryEnabled = true;
unsigned factoryCalls, findCalls;

void* FindVar(const void*, const char* name)
{
    ++findCalls;
    if (registered)
        for (unsigned i = 0; i < 6; ++i)
            if (std::strcmp(name, names[i]) == 0)
                return variables[i];
    return nullptr;
}

Slot slots[17]{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
               nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, FindVar};
MockCvar mock{slots};
}

extern "C" __declspec(dllexport) void* CreateInterface(const char* name, int* status)
{
    ++factoryCalls;
    const bool found = factoryEnabled && std::strcmp(name, "VEngineCvar007") == 0;
    if (status)
        *status = found ? 0 : 1;
    return found ? &mock : nullptr;
}

extern "C" __declspec(dllexport) void SetPercentage(float value)
{
    registered = true;
    std::memcpy(variables[1] + 0x58, &value, sizeof(value));
}

extern "C" __declspec(dllexport) void DisableFactory() { factoryEnabled = false; }
extern "C" __declspec(dllexport) unsigned GetFactoryCalls() { return factoryCalls; }
extern "C" __declspec(dllexport) unsigned GetFindCalls() { return findCalls; }
