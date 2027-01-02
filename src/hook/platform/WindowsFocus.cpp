// SPDX-License-Identifier: MIT
#include "hook/platform/WindowsFocus.hpp"

#include <windows.h>

#include <array>
#include <cstddef>
#include <optional>

namespace st::windows {
namespace {

std::optional<DWORD> integrityLevel(HANDLE process)
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(process, TOKEN_QUERY, &token))
        return std::nullopt;
    alignas(TOKEN_MANDATORY_LABEL)
        std::array<std::byte, sizeof(TOKEN_MANDATORY_LABEL) + SECURITY_MAX_SID_SIZE> storage{};
    DWORD length = 0;
    const bool read = GetTokenInformation(token, TokenIntegrityLevel, storage.data(),
        static_cast<DWORD>(storage.size()), &length) != 0;
    CloseHandle(token);
    if (!read)
        return std::nullopt;

    const auto* label = reinterpret_cast<const TOKEN_MANDATORY_LABEL*>(storage.data());
    if (!IsValidSid(label->Label.Sid))
        return std::nullopt;
    const DWORD count = *GetSidSubAuthorityCount(label->Label.Sid);
    if (!count)
        return std::nullopt;
    return *GetSidSubAuthority(label->Label.Sid, count - 1);
}

} // namespace

FocusTarget foregroundFocus()
{
    const HWND foreground = GetForegroundWindow();
    if (!foreground)
        return {};
    DWORD process = 0;
    const DWORD thread = GetWindowThreadProcessId(foreground, &process);
    GUITHREADINFO info{};
    info.cbSize = static_cast<DWORD>(sizeof(info));
    if (!thread || !process || !GetGUIThreadInfo(thread, &info) || !info.hwndFocus)
        return {};
    DWORD controlProcess = 0;
    const DWORD controlThread = GetWindowThreadProcessId(info.hwndFocus, &controlProcess);
    if (controlThread != thread || controlProcess != process || GetForegroundWindow() != foreground)
        return {};
    return {reinterpret_cast<std::uintptr_t>(foreground), reinterpret_cast<std::uintptr_t>(info.hwndFocus),
            process, thread};
}

bool mayEditControl(std::uintptr_t control)
{
    const HWND window = reinterpret_cast<HWND>(control);
    wchar_t className[256]{};
    if (!window || !GetClassNameW(window, className, static_cast<int>(std::size(className))))
        return false;
    if (CompareStringOrdinal(className, -1, L"Edit", -1, TRUE) != CSTR_EQUAL
        && CompareStringOrdinal(className, 8, L"RichEdit", 8, TRUE) != CSTR_EQUAL)
        return true;

    SetLastError(ERROR_SUCCESS);
    const auto style = GetWindowLongPtrW(window, GWL_STYLE);
    return (style != 0 || GetLastError() == ERROR_SUCCESS) && !(style & ES_PASSWORD);
}

bool mayDeliverToProcess(std::uint32_t process)
{
    if (!process || process == GetCurrentProcessId())
        return false;
    static const auto ours = integrityLevel(GetCurrentProcess());
    if (!ours || *ours >= SECURITY_MANDATORY_HIGH_RID)
        return false;
    const HANDLE target = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process);
    if (!target)
        return false;
    const auto theirs = integrityLevel(target);
    CloseHandle(target);
    return theirs && mayDeliverAtIntegrity(*ours, *theirs);
}

bool mayDeliverAtIntegrity(std::uint32_t sender, std::uint32_t target)
{
    return sender < SECURITY_MANDATORY_HIGH_RID && target <= sender;
}

std::wstring processImageName(std::uint32_t process)
{
    std::wstring path(32768, L'\0');
    const HANDLE target = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process);
    if (!target)
        return {};
    DWORD length = static_cast<DWORD>(path.size());
    const bool found = QueryFullProcessImageNameW(target, 0, path.data(), &length) != 0;
    CloseHandle(target);
    if (!found)
        return {};
    path.resize(length);
    const auto separator = path.find_last_of(L"\\/");
    return separator == std::wstring::npos ? path : path.substr(separator + 1);
}

bool sameImageName(std::wstring_view left, std::wstring_view right)
{
    return !left.empty() && left.size() == right.size()
        && CompareStringOrdinal(left.data(), static_cast<int>(left.size()),
                                right.data(), static_cast<int>(right.size()), TRUE) == CSTR_EQUAL;
}

} // namespace st::windows
