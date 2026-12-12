#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <intrin.h>
#include <tlhelp32.h>

#include "controller_settings.hpp"
#include "settings_file.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <cmath>
#include <string>
#include <io.h>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

namespace
{
#ifdef AIMASSIST_PERSONAL
constexpr char kVersion[] = "0.3.3+local.1";
#else
constexpr char kVersion[] = "0.3.7";
#endif
using namespace controller;
using Variables = std::array<const void*, Count>;
constexpr std::array<unsigned char, 32> kClientSha256{
    0x00, 0x2b, 0x36, 0x48, 0x7f, 0xec, 0x7c, 0x98, 0x88, 0x29, 0x29, 0xfb, 0xcc, 0xdb, 0x50, 0x6d,
    0x01, 0x46, 0xbb, 0xf3, 0x27, 0x0c, 0xbb, 0x96, 0x4a, 0x4d, 0x21, 0xc5, 0xed, 0xf7, 0xee, 0xbc};

constexpr std::array<unsigned char, 32> kEngineSha256{
    0x58, 0xeb, 0x1a, 0x1b, 0x44, 0xb3, 0x02, 0x75, 0xbd, 0xd2, 0x13, 0x68, 0xde, 0x26, 0x4d, 0x85,
    0x6b, 0xc3, 0x10, 0xd3, 0x7d, 0x93, 0xa0, 0xf7, 0x6f, 0x11, 0x1f, 0x00, 0x26, 0x91, 0x34, 0x87};
constexpr std::uintptr_t kConVarTable = 0x67FD28;
constexpr std::uintptr_t kConVarSetFloat = 0x417C10;
constexpr std::uintptr_t kConVarClamp = 0x416D40;
using ConVarSetFloat = void (*)(void*, float);
using HookFunction = void (*)();

// The checked v3 holders share these layout contracts. We do not use initData.
struct PluginNorthstarData
{
    HMODULE pluginHandle;
    std::uint64_t size;
};

struct CSquirrelVM;

struct Site
{
    std::uint32_t block;
    unsigned offset, size;
    std::array<unsigned char, 16> expected;
    HookFunction handler;
    std::uintptr_t* continuation;
};

const std::array<Site, 5> kSites{{
    {0x9B530, 1, 8, {0xcc, 0x41, 0x0f, 0x28, 0xf3, 0x48, 0x8d, 0x55, 0x80, 0x48, 0x8d, 0x4c, 0x24, 0x30, 0x41, 0x0f},
     AdsHook, &g_adsContinue},
    {0x999C0, 4, 8, {0x44, 0x0f, 0x59, 0xc8, 0x41, 0x0f, 0x28, 0xc5, 0x41, 0x0f, 0x28, 0xcb, 0xf3, 0x41, 0x0f, 0x59},
     FrictionHook, &g_frictionContinue},
    {0x99A80, 4, 11, {0x89, 0x44, 0x24, 0x40, 0x44, 0x0f, 0xb6, 0xce, 0xf3, 0x44, 0x0f, 0x11, 0x54, 0x24, 0x38, 0xf3},
     AccelerationGateHook, &g_accelerationGateContinue},
    {0x99AB0, 0, 5, {0x48, 0x85, 0xff, 0x74, 0x35, 0x48, 0x8b, 0xcf, 0xe8, 0x43, 0x80, 0x01, 0x00, 0x48, 0x8b, 0xf0},
     AccelerationOutputHook, &g_accelerationOutputContinue},
    {0x99BC0, 6, 9, {0x10, 0x8d, 0xcc, 0x00, 0x00, 0x00, 0xf3, 0x0f, 0x58, 0x06, 0xf3, 0x0f, 0x58, 0x4e, 0x04, 0xf3},
     RotationHook, &g_rotationContinue},
}};

HMODULE selfModule;
std::atomic<HMODULE> clientModule;
std::atomic<HMODULE> vstdlibModule;
HMODULE cvarFactoryModule;
void* cvarInterface;
Variables variables{};
ConVarSetFloat settingSetter;
FrameSettings frameSettings;
assist_settings::SettingsFile<Count> preferences;
bool settingsReady;
bool started, attempted, installed, pinned;
unsigned retryFrames;

std::wstring PluginFilePath(const wchar_t* filename)
{
    wchar_t path[32768]{};
    const DWORD length = GetModuleFileNameW(selfModule, path, static_cast<DWORD>(std::size(path)));
    if (!length || length >= std::size(path))
        return {};
    const auto* tail = wcsrchr(path, L'\\');
    if (!tail)
        return {};
    std::wstring result(path, static_cast<size_t>(tail - path + 1));
    result.append(filename);
    return result;
}

void Log(const char* message)
{
    SYSTEMTIME now{};
    GetLocalTime(&now);
    char line[640]{};
    std::snprintf(line, sizeof(line),
                  "[%04u-%02u-%02u %02u:%02u:%02u.%03u pid=%lu] [AimAssistScale %s] %s\n",
                  now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond,
                  now.wMilliseconds, GetCurrentProcessId(), kVersion, message);
    OutputDebugStringA(line);

    const auto path = PluginFilePath(L"AimAssistScale.log");
    FILE* log = nullptr;
    if (!path.empty() && !_wfopen_s(&log, path.c_str(), L"ab"))
    {
        std::fputs(line, log);
        std::fclose(log);
    }
}

struct FileHandle
{
    explicit FileHandle(HANDLE handle) : value(handle) {}
    ~FileHandle() { if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value); }
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;
    HANDLE value;
};

bool VerifyModuleHash(HMODULE module, const std::array<unsigned char, 32>& expected)
{
    wchar_t path[32768]{};
    const DWORD length = GetModuleFileNameW(module, path, static_cast<DWORD>(std::size(path)));
    if (!length || length >= std::size(path))
        return false;

    FileHandle file(CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr));
    if (file.value == INVALID_HANDLE_VALUE)
        return false;

    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        return false;

    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    unsigned char buffer[64 * 1024];
    DWORD count = 0;
    while (ok)
    {
        ok = ReadFile(file.value, buffer, sizeof(buffer), &count, nullptr) != FALSE;
        if (!ok || !count)
            break;
        ok = BCryptHashData(hash, buffer, count, 0) >= 0;
    }
    std::array<unsigned char, 32> digest{};
    ok = ok && BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0;
    if (hash)
        BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return ok && digest == expected;
}

const void* FindVar(void* cvar, const char* name)
{
    // VEngineCvar007 slot 16 is the const FindVar overload on these client builds.
    using Find = const void* (*)(const void*, const char*);
    const auto table = *static_cast<void***>(cvar);
    return reinterpret_cast<Find>(table[16])(cvar, name);
}

void* ResolveCvar(HMODULE module)
{
    using Factory = void* (*)(const char*, int*);
    const auto factory = reinterpret_cast<Factory>(GetProcAddress(module, "CreateInterface"));
    if (!factory)
        return nullptr;
    int result = 1;
    void* cvar = factory("VEngineCvar007", &result);
    return result == 0 ? cvar : nullptr;
}

float ConVarPercentage(const void* var)
{
    // VEngineCvar007 FindVar returns ConVar. CVValue_t at +0x48 holds
    // the float at +0x58. Access stays on the launcher RunFrame thread.
    float value;
    std::memcpy(&value, static_cast<const unsigned char*>(var) + 0x58, sizeof(value));
    return value;
}

ConVarSetFloat EnableNativeBounds(HMODULE engine)
{
    if (!VerifyModuleHash(engine, kEngineSha256))
        return nullptr;

    const auto base = reinterpret_cast<std::uintptr_t>(engine);
    const auto table = base + kConVarTable;
    for (const auto* variable : variables)
    {
        const auto* bytes = static_cast<const unsigned char*>(variable);
        std::uintptr_t actualTable;
        const void* parent;
        std::memcpy(&actualTable, bytes, sizeof(actualTable));
        std::memcpy(&parent, bytes + 0x38, sizeof(parent));
        if (actualTable != table || parent != variable)
            return nullptr;
    }

    std::uintptr_t setter, clamp;
    std::memcpy(&setter, reinterpret_cast<const void*>(table + 13 * sizeof(setter)), sizeof(setter));
    std::memcpy(&clamp, reinterpret_cast<const void*>(table + 16 * sizeof(clamp)), sizeof(clamp));
    if (setter != base + kConVarSetFloat || clamp != base + kConVarClamp)
        return nullptr;

    for (size_t i = 0; i < variables.size(); ++i)
        SetNativePercentageBounds(const_cast<void*>(variables[i]), SettingMaximum(i));
    return reinterpret_cast<ConVarSetFloat>(setter);
}

bool RefreshSettings()
{
    return frameSettings.Refresh(
        [](size_t i) { return ConVarPercentage(variables[i]); },
        [](size_t i, float value) {
            if (settingSetter)
                settingSetter(const_cast<void*>(variables[i]), value);
        });
}

void LogSettings(const char* stage, const Settings& v)
{
    char text[320]{};
    std::snprintf(text, sizeof(text),
                  "%s mode=%.9g general=%.9g friction=%.9g rotation=%.9g ads=%.9g turn=%.9g",
                  stage, v[Mode], v[General], v[Friction], v[Rotation], v[Ads], v[Turn]);
    Log(text);
}

void LogEffective()
{
    char text[320]{};
    std::snprintf(text, sizeof(text),
                  "effective path=%s friction=%.9g rotation=%.9g ads=%.9g turn=%.9g",
                  installed ? "installed" : (attempted ? "unavailable" : "original"),
                  g_strength.load(), g_rotationStrength.load(), g_adsStrength.load(), g_turnSuppression.load());
    Log(text);
}

bool RestoreSettings()
{
    if (!settingSetter)
        return false;
    Settings saved{};
    std::string text;
    using assist_settings::ReadResult;
    const auto result = assist_settings::ReadFile(preferences.path, text);
    if (result == ReadResult::Found)
    {
        if (!assist_settings::ParseJson(text, kCvars, saved))
        {
            Log("invalid settings JSON; keeping live values");
            return false;
        }
    }
    else
    {
        if (result != ReadResult::Missing ||
            assist_settings::ReadFile(PluginFilePath(L"AimAssistScale.settings"), text) != ReadResult::Found)
            return false;
        char trailing;
        if (sscanf_s(text.c_str(), "aimscale-v1 %f %f %f %f %f %f %c",
                     &saved[Mode], &saved[General], &saved[Friction], &saved[Rotation], &saved[Ads],
                     &saved[Turn], &trailing, 1u) != Count ||
            std::any_of(saved.begin(), saved.end(), [](float value) { return !std::isfinite(value); }))
            return false;
        preferences.migrate = true;
    }
    Settings live{};
    for (size_t i = 0; i < Count; ++i)
        live[i] = ConVarPercentage(variables[i]);
    LogSettings("startup live", live);
    LogSettings("startup disk", saved);
    const auto merged = MergeStartup(live, saved);
    preferences.saved = saved;
    for (size_t i = 0; i < Count; ++i)
        if (live[i] != merged[i])
            settingSetter(const_cast<void*>(variables[i]), merged[i]);
    return true;
}

unsigned char* AllocateRelayPage(std::uintptr_t base, const SYSTEM_INFO& system)
{
    const auto granularity = static_cast<std::uintptr_t>(system.dwAllocationGranularity);
    const auto maxAddress = reinterpret_cast<std::uintptr_t>(system.lpMaximumApplicationAddress);
    // Margin keeps all game call sites within a signed rel32 displacement.
    constexpr std::uintptr_t span = 0x70000000;
    const auto min = std::max(base > span ? base - span : 0,
                              reinterpret_cast<std::uintptr_t>(system.lpMinimumApplicationAddress));
    const auto max = std::min(base + span, maxAddress);
    auto candidate = min;

    while (candidate < max)
    {
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQuery(reinterpret_cast<void*>(candidate), &region, sizeof(region)))
            break;
        const auto end = reinterpret_cast<std::uintptr_t>(region.BaseAddress) + region.RegionSize;
        if (end <= candidate)
            break;

        if (region.State == MEM_FREE)
        {
            const auto aligned = (candidate + granularity - 1) & ~(granularity - 1);
            if (aligned < max && aligned + system.dwPageSize <= end)
            {
                auto* relay = VirtualAlloc(reinterpret_cast<void*>(aligned), system.dwPageSize,
                                           MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
                if (relay)
                    return static_cast<unsigned char*>(relay);
            }
        }
        candidate = end;
    }
    return nullptr;
}

using Bytes = std::array<unsigned char, 16>;

bool BuildDetour(const Site& site, std::uintptr_t block, std::uintptr_t relay, Bytes& replacement)
{
    const auto jumpEnd = static_cast<std::int64_t>(block + site.offset + 5);
    const auto displacement = static_cast<std::int64_t>(relay) - jumpEnd;
    if (displacement < std::numeric_limits<std::int32_t>::min() ||
        displacement > std::numeric_limits<std::int32_t>::max())
        return false;
    replacement = site.expected;
    replacement[site.offset] = 0xe9;
    const auto rel32 = static_cast<std::int32_t>(displacement);
    std::memcpy(replacement.data() + site.offset + 1, &rel32, sizeof(rel32));
    std::fill(replacement.begin() + site.offset + 5, replacement.begin() + site.offset + site.size, static_cast<unsigned char>(0x90));
    return true;
}

bool ExchangeBlock(unsigned char* block, const Bytes& expected, const Bytes& replacement)
{
    alignas(16) long long comparand[2]{};
    long long desired[2]{};
    std::memcpy(comparand, expected.data(), sizeof(comparand));
    std::memcpy(desired, replacement.data(), sizeof(desired));
    return _InterlockedCompareExchange128(reinterpret_cast<volatile long long*>(block),
                                           desired[1], desired[0], comparand) != 0;
}

struct WritablePages
{
    ~WritablePages()
    {
        for (unsigned i = used; i > 0; --i)
        {
            DWORD scratch;
            if (!VirtualProtect(pages[i - 1], pageSize, protections[i - 1], &scratch))
                Log("warning: original code-page protection could not be restored");
        }
    }
    bool Add(unsigned char* address)
    {
        auto* page = reinterpret_cast<unsigned char*>(reinterpret_cast<std::uintptr_t>(address) & ~(pageSize - 1));
        for (unsigned i = 0; i < used; ++i)
            if (pages[i] == page)
                return true;
        if (!VirtualProtect(page, pageSize, PAGE_EXECUTE_READWRITE, &protections[used]))
            return false;
        pages[used++] = page;
        return true;
    }
    size_t pageSize;
    std::array<void*, kSites.size()> pages{};
    std::array<DWORD, kSites.size()> protections{};
    unsigned used = 0;
};

struct ThreadPause
{
    struct Entry { HANDLE handle; bool suspended; };
    std::vector<Entry> threads;

    ~ThreadPause()
    {
        for (auto it = threads.rbegin(); it != threads.rend(); ++it)
        {
            if (it->suspended)
                ResumeThread(it->handle);
            CloseHandle(it->handle);
        }
    }

    bool Enumerate()
    {
        const DWORD pid = GetCurrentProcessId(), self = GetCurrentThreadId();
        FileHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0));
        if (snapshot.value == INVALID_HANDLE_VALUE)
            return false;
        THREADENTRY32 entry{};
        entry.dwSize = sizeof(entry);
        if (!Thread32First(snapshot.value, &entry))
            return false;
        do
        {
            if (entry.dwSize >= offsetof(THREADENTRY32, th32OwnerProcessID) + sizeof(DWORD) &&
                entry.th32OwnerProcessID == pid && entry.th32ThreadID != self)
            {
                HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | SYNCHRONIZE,
                                           FALSE, entry.th32ThreadID);
                if (!thread)
                {
                    if (GetLastError() != ERROR_INVALID_PARAMETER)
                        return false;
                }
                else
                    threads.push_back({thread, false});
            }
            entry.dwSize = sizeof(entry);
        } while (Thread32Next(snapshot.value, &entry));
        return GetLastError() == ERROR_NO_MORE_FILES;
    }

    bool SuspendOutsideSites(std::uintptr_t base)
    {
        for (auto& thread : threads)
        {
            if (SuspendThread(thread.handle) == DWORD(-1))
            {
                if (WaitForSingleObject(thread.handle, 0) == WAIT_OBJECT_0)
                    continue;
                return false;
            }
            thread.suspended = true;
            CONTEXT context{};
            context.ContextFlags = CONTEXT_CONTROL;
            if (!GetThreadContext(thread.handle, &context))
                return false;
            for (const auto& site : kSites)
            {
                const auto start = base + site.block + site.offset;
                if (context.Rip >= start && context.Rip < start + site.size)
                    return false;
            }
        }
        return true;
    }
};

bool Install(HMODULE client)
{
    if (!VerifyModuleHash(client, kClientSha256))
    {
        Log("client.dll SHA-256 check failed; no detours installed");
        return false;
    }
    if (!IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE128))
    {
        Log("CMPXCHG16B unavailable; no detours installed");
        return false;
    }

    auto* image = reinterpret_cast<unsigned char*>(client);
    const auto base = reinterpret_cast<std::uintptr_t>(image);
    for (const auto& site : kSites)
    {
        if (std::memcmp(image + site.block, site.expected.data(), site.expected.size()))
        {
            Log("live instruction bytes did not match; no detours installed");
            return false;
        }
    }

    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    auto* relay = AllocateRelayPage(base, system);
    if (!relay)
    {
        Log("could not allocate an in-range relay page");
        return false;
    }

    std::array<Bytes, kSites.size()> replacements{};
    for (unsigned i = 0; i < kSites.size(); ++i)
    {
        const auto& site = kSites[i];
        auto* relayEntry = relay + i * 16;
        // jmp qword ptr [rip+0]; <64-bit absolute destination>
        constexpr unsigned char indirect[]{0xff, 0x25, 0, 0, 0, 0};
        std::memcpy(relayEntry, indirect, sizeof(indirect));
        const auto handler = reinterpret_cast<std::uintptr_t>(site.handler);
        std::memcpy(relayEntry + sizeof(indirect), &handler, sizeof(handler));
        *site.continuation = base + site.block + site.offset + site.size;
        if (!BuildDetour(site, base + site.block, reinterpret_cast<std::uintptr_t>(relayEntry), replacements[i]))
        {
            VirtualFree(relay, 0, MEM_RELEASE);
            Log("relay displacement did not fit rel32");
            return false;
        }
    }
    g_adsSkip = base + 0x9B65B;
    g_accelerationNoPlayer = base + 0x99AEA;

    DWORD oldProtection;
    if (!VirtualProtect(relay, system.dwPageSize, PAGE_EXECUTE_READ, &oldProtection) ||
        !FlushInstructionCache(GetCurrentProcess(), relay, system.dwPageSize))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        Log("could not publish the relay page");
        return false;
    }

    WritablePages writable{system.dwPageSize};
    for (const auto& site : kSites)
    {
        if (!writable.Add(image + site.block))
        {
            VirtualFree(relay, 0, MEM_RELEASE);
            Log("could not open the game code pages for patching");
            return false;
        }
    }

    HMODULE pin{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(selfModule), &pin))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        Log("could not pin the plugin before modifying the game");
        return false;
    }
    pinned = true;

    unsigned applied = 0;
    bool ok = false, rollbackOk = true;
    {
        ThreadPause pause;
        // All allocations and locking setup precede suspension. While paused,
        // only patching and Win32 thread/cache operations are performed.
        if (pause.Enumerate() && pause.SuspendOutsideSites(base))
        {
            for (; applied < kSites.size(); ++applied)
                if (!ExchangeBlock(image + kSites[applied].block, kSites[applied].expected, replacements[applied]))
                    break;
            ok = applied == kSites.size() &&
                 FlushInstructionCache(GetCurrentProcess(), image, 0x9B540) != FALSE;
            if (!ok)
            {
                while (applied)
                {
                    --applied;
                    rollbackOk = ExchangeBlock(image + kSites[applied].block,
                                               replacements[applied], kSites[applied].expected) && rollbackOk;
                }
                rollbackOk = FlushInstructionCache(GetCurrentProcess(), image, 0x9B540) != FALSE && rollbackOk;
            }
        }
    }
    if (!ok)
    {
        if (rollbackOk)
            VirtualFree(relay, 0, MEM_RELEASE);
        Log(rollbackOk ? "patch transaction declined or rolled back; scale stays at 100%"
                       : "rollback could not be confirmed; relay retained and scale locked at 100%");
        return false;
    }
    Log("validated client SHA-256 and installed all five gun aim-assist detours");
    return true;
}

void CaptureLoadedModules()
{
    if (auto module = GetModuleHandleW(L"client.dll"))
        clientModule.store(module);
    if (auto module = GetModuleHandleW(L"vstdlib.dll"))
        vstdlibModule.store(module);
}

class PluginId
{
public:
    virtual const char* GetString(int field)
    {
        return field == 0 || field == 1 || field == 2 ? "AimAssistScale" : nullptr;
    }
    virtual std::int64_t GetField(int field)
    {
        if (field == 0) return 2; // Client context.
        if (field == 1) return 0x2AABC8;
        return 0;
    }
};

bool InitializeSettings()
{
    if (retryFrames)
    {
        --retryFrames;
        return false;
    }
    const auto library = vstdlibModule.load();
    if (!library)
        return false;
    if (library != cvarFactoryModule)
    {
        cvarFactoryModule = library;
        cvarInterface = ResolveCvar(library);
        if (!cvarInterface)
            Log("VEngineCvar007 unavailable; scale stays at 100%");
    }
    if (!cvarInterface)
        return false;
    for (size_t i = 0; i < kCvars.size(); ++i)
        variables[i] = FindVar(cvarInterface, kCvars[i]);
    if (std::find(variables.begin(), variables.end(), nullptr) != variables.end())
    {
        retryFrames = 119;
        return false;
    }
    const auto engine = GetModuleHandleW(L"engine.dll");
    if (!engine)
        return false;
    settingSetter = EnableNativeBounds(engine);
    preferences.path = PluginFilePath(L"AimAssistScale.settings.json");
    const bool restored = RestoreSettings();
    RefreshSettings();
    // Compare the first snapshot with the file, not with itself. A command
    // entered before Init must be persisted even without another change.
    if (!restored)
    {
        preferences.saved = frameSettings.values;
        if (settingSetter && !preferences.path.empty() &&
            GetFileAttributesW(preferences.path.c_str()) == INVALID_FILE_ATTRIBUTES &&
            GetLastError() == ERROR_FILE_NOT_FOUND)
            preferences.migrate = true;
    }
    LogSettings(restored ? "startup merged" : "startup current", frameSettings.values);
    settingsReady = true;
    Log(settingSetter ? "enforced native ConVar bounds for all settings"
                      : "native ConVar limits unavailable; calculation limits remain active");
    return true;
}

void PublishEffects(const Effects& effects)
{
    const auto [friction, rotation, ads, turn] = effects;
    const bool enteringZero = friction == 0.0f && rotation == 0.0f && ads == 0.0f && turn == 0.0f &&
        (g_strength.load(std::memory_order_relaxed) != 0.0f ||
         g_rotationStrength.load(std::memory_order_relaxed) != 0.0f ||
         g_adsStrength.load(std::memory_order_relaxed) != 0.0f ||
         g_turnSuppression.load(std::memory_order_relaxed) != 0.0f);
    g_strength.store(friction, std::memory_order_relaxed);
    g_rotationStrength.store(rotation, std::memory_order_relaxed);
    g_adsStrength.store(ads, std::memory_order_relaxed);
    g_turnSuppression.store(turn, std::memory_order_relaxed);
    if (enteringZero)
        Log("applied 0% gun aim-assist strength");
}

class PluginCallbacks
{
public:
    virtual void Init(HMODULE, const PluginNorthstarData*, bool)
    {
        CaptureLoadedModules();
        started = true;
        Log("initialized; waiting for the game and the companion mod's ConVar");
    }
    virtual void Finalize() { CaptureLoadedModules(); }
    virtual bool Unload() { return !pinned; }
    virtual void OnSqvmCreated(CSquirrelVM*) {}
    virtual void OnSqvmDestroying(CSquirrelVM*) {}
    virtual void OnLibraryLoaded(HMODULE module, const char* name)
    {
        if (!name)
            return;
        // Some hosts supply a filename, others pass through a full module path.
        for (const char* cursor = name; *cursor; ++cursor)
            if (*cursor == '\\' || *cursor == '/')
                name = cursor + 1;
        if (!_stricmp(name, "client.dll") || !_stricmp(name, "client"))
            clientModule.store(module);
        if (!_stricmp(name, "vstdlib.dll") || !_stricmp(name, "vstdlib"))
            vstdlibModule.store(module);
    }
    virtual void RunFrame()
    {
        if (!started)
            return;
        const bool first = !settingsReady;
        if (first && !InitializeSettings())
            return;

        const auto previous = frameSettings.values;
        const bool changed = RefreshSettings();
        const bool edited = previous != frameSettings.values;
        if (edited)
            LogSettings("live changed", frameSettings.values);
        if (!preferences.path.empty() && (preferences.migrate || preferences.saved != frameSettings.values))
        {
            preferences.SaveIfChanged(kCvars, frameSettings.values, Log,
                                      "could not save AimAssistScale.settings.json; will retry");
            if (!preferences.migrate && preferences.saved == frameSettings.values)
                LogSettings("JSON saved", preferences.saved);
        }

        if (installed)
        {
            if (changed)
                PublishEffects(frameSettings.effects);
            if (edited)
                LogEffective();
            return;
        }
        if (first || edited)
            LogEffective();
        // A late client notification can arrive with no further setting change.
        if (attempted || frameSettings.effects == Effects{1, 1, 1, 1})
            return;
        const auto client = clientModule.load();
        if (!client)
            return;
        attempted = true;
        installed = Install(client);
        if (installed)
            PublishEffects(frameSettings.effects);
        LogEffective();
    }
};

PluginId id;
PluginCallbacks callbacks;
} // namespace

extern "C" __declspec(dllexport) void* CreateInterface(const char* name, int* status)
{
    void* result = nullptr;
    if (name && !std::strcmp(name, "PluginId001"))
        result = &id;
    else if (name && !std::strcmp(name, "PluginCallbacks001"))
        result = &callbacks;
    if (status)
        *status = result ? 0 : 1;
    return result;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        selfModule = self;
    return TRUE;
}
