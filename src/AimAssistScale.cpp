#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <intrin.h>
#include <tlhelp32.h>

#include "hooks.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

namespace
{
constexpr char kVersion[] = "0.2.3";
constexpr char kCvar[] = "aimassist_strength_pct";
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

const std::array<Site, 4> kSites{{
    {0x9B530, 1, 8, {0xcc, 0x41, 0x0f, 0x28, 0xf3, 0x48, 0x8d, 0x55, 0x80, 0x48, 0x8d, 0x4c, 0x24, 0x30, 0x41, 0x0f},
     AdsHook, &g_adsContinue},
    {0x999C0, 4, 8, {0x44, 0x0f, 0x59, 0xc8, 0x41, 0x0f, 0x28, 0xc5, 0x41, 0x0f, 0x28, 0xcb, 0xf3, 0x41, 0x0f, 0x59},
     FrictionHook, &g_frictionContinue},
    {0x99A80, 4, 11, {0x89, 0x44, 0x24, 0x40, 0x44, 0x0f, 0xb6, 0xce, 0xf3, 0x44, 0x0f, 0x11, 0x54, 0x24, 0x38, 0xf3},
     AccelerationGateHook, &g_accelerationGateContinue},
    {0x99BC0, 6, 9, {0x10, 0x8d, 0xcc, 0x00, 0x00, 0x00, 0xf3, 0x0f, 0x58, 0x06, 0xf3, 0x0f, 0x58, 0x4e, 0x04, 0xf3},
     RotationHook, &g_rotationContinue},
}};

HMODULE selfModule;
std::atomic<HMODULE> clientModule;
std::atomic<HMODULE> vstdlibModule;
HMODULE cvarFactoryModule;
void* cvarInterface;
const void* strengthConVar;
ConVarSetFloat strengthConVarSetter;
bool checkedNativeBounds;
bool started, attempted, installed, pinned;
unsigned retryFrames;

void Log(const char* message)
{
    char line[256]{};
    std::snprintf(line, sizeof(line), "[AimAssistScale %s] %s\n", kVersion, message);
    OutputDebugStringA(line);

    wchar_t path[32768]{};
    const DWORD length = GetModuleFileNameW(selfModule, path, static_cast<DWORD>(std::size(path)));
    if (!length || length >= std::size(path))
        return;
    auto* tail = wcsrchr(path, L'\\');
    if (!tail || wcscpy_s(tail + 1, std::size(path) - static_cast<size_t>(tail + 1 - path), L"AimAssistScale.log"))
        return;
    FILE* log = nullptr;
    if (!_wfopen_s(&log, path, L"ab"))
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

ConVarSetFloat EnableNativeBounds(HMODULE engine, const void* variable)
{
    if (!VerifyModuleHash(engine, kEngineSha256))
        return nullptr;

    const auto base = reinterpret_cast<std::uintptr_t>(engine);
    const auto* bytes = static_cast<const unsigned char*>(variable);
    std::uintptr_t table;
    const void* parent;
    std::memcpy(&table, bytes, sizeof(table));
    std::memcpy(&parent, bytes + 0x38, sizeof(parent));
    if (table != base + kConVarTable || parent != variable)
        return nullptr;

    std::uintptr_t setter, clamp;
    std::memcpy(&setter, reinterpret_cast<const void*>(table + 13 * sizeof(setter)), sizeof(setter));
    std::memcpy(&clamp, reinterpret_cast<const void*>(table + 16 * sizeof(clamp)), sizeof(clamp));
    if (setter != base + kConVarSetFloat || clamp != base + kConVarClamp)
        return nullptr;

    SetNativePercentageBounds(const_cast<void*>(variable));
    return reinterpret_cast<ConVarSetFloat>(setter);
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
    Log("validated client SHA-256 and installed all four gun aim-assist detours");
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
        if (!strengthConVar)
        {
            if (retryFrames)
            {
                --retryFrames;
                return;
            }
            const auto library = vstdlibModule.load();
            if (!library)
                return;
            if (library != cvarFactoryModule)
            {
                cvarFactoryModule = library;
                cvarInterface = ResolveCvar(library);
                if (!cvarInterface)
                    Log("VEngineCvar007 unavailable; scale stays at 100%");
            }
            if (!cvarInterface)
                return;
            strengthConVar = FindVar(cvarInterface, kCvar);
            if (!strengthConVar)
            {
                retryFrames = 119;
                return;
            }
        }

        if (!checkedNativeBounds)
        {
            if (const auto engine = GetModuleHandleW(L"engine.dll"))
            {
                checkedNativeBounds = true;
                strengthConVarSetter = EnableNativeBounds(engine, strengthConVar);
                Log(strengthConVarSetter ? "enforced native ConVar range 0-100"
                                         : "native ConVar range unavailable; calculated strength remains capped at 100%");
            }
        }

        const float percent = ConVarPercentage(strengthConVar);
        const float clamped = ClampPercentage(percent);
        if (strengthConVarSetter && clamped != percent)
            strengthConVarSetter(const_cast<void*>(strengthConVar), clamped);

        const float scale = StrengthFromPercentage(clamped);
        const auto client = clientModule.load();
        if (!attempted && client && scale != 1.0f)
        {
            attempted = true;
            installed = Install(client);
        }
        if (installed)
        {
            const float previous = g_strength.load(std::memory_order_relaxed);
            if (scale != previous)
            {
                g_strength.store(scale, std::memory_order_relaxed);
                if (scale == 0.0f)
                    Log("applied 0% gun aim-assist strength");
            }
        }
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
