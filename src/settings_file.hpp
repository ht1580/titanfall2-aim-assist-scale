#pragma once

#include "settings_json.hpp"

#include <cerrno>
#include <cstdio>
#include <io.h>
#include <string>
#include <string_view>
#include <windows.h>

namespace assist_settings
{
enum class ReadResult { Missing, Invalid, Found };

inline ReadResult ReadFile(const std::wstring& path, std::string& contents)
{
    if (path.empty())
        return ReadResult::Invalid;
    FILE* file = nullptr;
    const auto error = _wfopen_s(&file, path.c_str(), L"rb");
    if (error)
        return error == ENOENT ? ReadResult::Missing : ReadResult::Invalid;
    char buffer[1024];
    const auto length = std::fread(buffer, 1, sizeof(buffer), file);
    const bool complete = length < sizeof(buffer) && !std::ferror(file);
    if (std::fclose(file) || !complete)
        return ReadResult::Invalid;
    contents.assign(buffer, length);
    return ReadResult::Found;
}

inline bool WriteFile(const std::wstring& path, std::string_view contents)
{
    if (path.empty() || contents.empty())
        return false;
    const auto temporary = path + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    FILE* file = nullptr;
    if (_wfopen_s(&file, temporary.c_str(), L"wb"))
        return false;
    const bool written = std::fwrite(contents.data(), 1, contents.size(), file) == contents.size() &&
                         std::fflush(file) == 0 && _commit(_fileno(file)) == 0;
    const bool closed = std::fclose(file) == 0;
    if (written && closed && MoveFileExW(temporary.c_str(), path.c_str(),
                                        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(temporary.c_str());
    return false;
}

// Keep disk state independent from the live values. An unchanged frame can
// still need to migrate an old file or retry a failed write.
template<std::size_t N>
struct SettingsFile
{
    std::wstring path;
    std::array<float, N> saved{};
    bool migrate{};
    ULONGLONG retryAfter{};

    void SaveIfChanged(const std::array<const char*, N>& names, const std::array<float, N>& current,
                       void (*log)(const char*), const char* failure)
    {
        if ((!migrate && current == saved) || GetTickCount64() < retryAfter)
            return;
        if (WriteFile(path, FormatJson(names, current)))
        {
            saved = current;
            migrate = false;
            retryAfter = 0;
            return;
        }
        if (!retryAfter)
            log(failure);
        retryAfter = GetTickCount64() + 2000;
    }
};
}
