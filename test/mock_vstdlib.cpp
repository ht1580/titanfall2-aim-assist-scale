#include <cstring>

namespace
{
using Slot = void* (*)(const void*, const char*);
struct MockCvar
{
    Slot* vtable;
};

alignas(8) unsigned char variable[0x60]{};
bool registered, factoryEnabled = true;
unsigned factoryCalls, findCalls;

void* FindVar(const void*, const char* name)
{
    ++findCalls;
    return registered && std::strcmp(name, "aimassist_strength_pct") == 0 ? variable : nullptr;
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
    std::memcpy(variable + 0x58, &value, sizeof(value));
}

extern "C" __declspec(dllexport) void DisableFactory() { factoryEnabled = false; }
extern "C" __declspec(dllexport) unsigned GetFactoryCalls() { return factoryCalls; }
extern "C" __declspec(dllexport) unsigned GetFindCalls() { return findCalls; }
