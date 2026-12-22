// SPDX-License-Identifier: MIT
// Opt-in interactive probe for the real Windows keyboard hook.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#include "core/RuleEngineRegistry.hpp"
#include "hook/HookService.hpp"
#include "windows_probe_input.hpp"
#include "windows_probe_samples.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <cstdio>
#include <cstdarg>
#include <cwchar>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr DWORD kChildMaxMs = 120'000;
constexpr DWORD kReadyMaxMs = 8'000;
constexpr DWORD kDrainMaxMs = 3'000;
constexpr wchar_t kWindowClass[] = L"SchnellerTypeHookProbeWindow";
using probe::kEndKey;
using probe::kModes;
using probe::ProbeMode;
using probe::Sample;

const ProbeMode* findMode(std::string_view flag)
{
    const auto mode = std::find_if(std::begin(kModes), std::end(kModes),
                                   [flag](const ProbeMode& selected) { return selected.flag == flag; });
    return mode == std::end(kModes) ? nullptr : mode;
}

std::wstring widenAscii(std::string_view text)
{
    return std::wstring(text.begin(), text.end());
}

void log(bool error, const wchar_t* format, ...)
{
    wchar_t buffer[4096]{};
    va_list args;
    va_start(args, format);
    std::vswprintf(buffer, std::size(buffer), format, args);
    va_end(args);
    const int size = WideCharToMultiByte(CP_UTF8, 0, buffer, -1, nullptr, 0, nullptr, nullptr);
    std::string text(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, buffer, -1, text.data(), size, nullptr, nullptr);
    DWORD written = 0;
    WriteFile(GetStdHandle(error ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE),
              text.data(), static_cast<DWORD>(text.size() - 1), &written, nullptr);
}

struct Handles {
    HANDLE ready = nullptr;
    HANDLE stop = nullptr;
    PROCESS_INFORMATION child{};

    ~Handles()
    {
        if (stop)
            SetEvent(stop);
        if (child.hProcess) {
            if (WaitForSingleObject(child.hProcess, 5'000) == WAIT_TIMEOUT) {
                TerminateProcess(child.hProcess, 0xEE);
                WaitForSingleObject(child.hProcess, 1'000);
            }
            CloseHandle(child.hProcess);
            CloseHandle(child.hThread);
        }
        if (ready)
            CloseHandle(ready);
        if (stop)
            CloseHandle(stop);
    }
};

struct ScratchWindow {
    HWND window = nullptr;
    HWND edit = nullptr;
    HANDLE hookChild = nullptr; // Borrowed from Handles while the samples run.

    ~ScratchWindow()
    {
        if (window)
            DestroyWindow(window);
    }
};

void pumpMessages()
{
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT)
            continue;
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

bool scratchOwnsFocus(const ScratchWindow& scratch)
{
    pumpMessages();
    return (!scratch.hookChild || WaitForSingleObject(scratch.hookChild, 0) == WAIT_TIMEOUT)
           && scratch.window && scratch.edit && IsWindow(scratch.window) && IsWindow(scratch.edit)
           && GetForegroundWindow() == scratch.window && GetFocus() == scratch.edit;
}

bool capsLockIsOff()
{
    return (GetKeyState(VK_CAPITAL) & 1) == 0;
}

bool noCommandModifierHeld()
{
    return (GetAsyncKeyState(VK_CONTROL) & 0x8000) == 0
           && (GetAsyncKeyState(VK_MENU) & 0x8000) == 0
           && (GetAsyncKeyState(VK_SHIFT) & 0x8000) == 0
           && (GetAsyncKeyState(VK_LWIN) & 0x8000) == 0
           && (GetAsyncKeyState(VK_RWIN) & 0x8000) == 0;
}

bool acquireFocus(ScratchWindow& scratch)
{
    ShowWindow(scratch.window, SW_SHOWNORMAL);
    SetWindowPos(scratch.window, HWND_TOP, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    UpdateWindow(scratch.window);
    SetForegroundWindow(scratch.window);
    SetFocus(scratch.edit);
    const auto deadline = GetTickCount64() + 90'000;
    ULONGLONG focusedSince = 0;
    do {
        pumpMessages();
        if (GetForegroundWindow() == scratch.window)
            SetFocus(scratch.edit);
        if (scratchOwnsFocus(scratch)) {
            if (focusedSince == 0)
                focusedSince = GetTickCount64();
            if (GetTickCount64() - focusedSince >= 250)
                return true;
        } else {
            focusedSince = 0;
        }
        Sleep(25);
    } while (GetTickCount64() < deadline);
    log(true, L"Scratch state: visible=%d, foreground=%d, editFocus=%d\n",
                  IsWindowVisible(scratch.window), GetForegroundWindow() == scratch.window,
                  GetFocus() == scratch.edit);
    return false;
}

bool createScratchWindow(ScratchWindow& scratch, HINSTANCE instance)
{
    WNDCLASSW cls{};
    cls.lpfnWndProc = DefWindowProcW;
    cls.hInstance = instance;
    cls.hCursor = LoadCursorW(nullptr, IDC_IBEAM);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    cls.lpszClassName = kWindowClass;
    if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;

    scratch.window = CreateWindowExW(0, kWindowClass, L"schnellerTyp-e hook probe — scratch only",
                                     WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 820, 320,
                                     nullptr, nullptr, instance, nullptr);
    if (!scratch.window)
        return false;
    scratch.edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE
                                       | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL,
                                   12, 12, 780, 250, scratch.window,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(100)), instance, nullptr);
    if (!scratch.edit) {
        DestroyWindow(scratch.window);
        scratch.window = nullptr;
        return false;
    }
    return true;
}

bool makeChildCommand(std::wstring& command, const std::wstring& readyName,
                      const std::wstring& stopName, DWORD scratchProcess, const ProbeMode& mode)
{
    std::array<wchar_t, 32'768> path{};
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0 || length >= path.size())
        return false;
    command = L"\"" + std::wstring(path.data(), length) + L"\" --hook \"" + readyName
              + L"\" \"" + stopName + L"\" " + std::to_wstring(scratchProcess);
    if (!mode.flag.empty())
        command += L" " + widenAscii(mode.flag);
    return true;
}

bool launchHookChild(Handles& handles, const ProbeMode& mode)
{
    const DWORD processId = GetCurrentProcessId();
    const unsigned long long nonce = GetTickCount64();
    std::array<wchar_t, 160> readyName{};
    std::array<wchar_t, 160> stopName{};
    std::swprintf(readyName.data(), readyName.size(), L"Local\\schnellerTypHook_%lu_%llu_ready",
                  processId, nonce);
    std::swprintf(stopName.data(), stopName.size(), L"Local\\schnellerTypHook_%lu_%llu_stop",
                  processId, nonce);

    handles.ready = CreateEventW(nullptr, TRUE, FALSE, readyName.data());
    handles.stop = CreateEventW(nullptr, TRUE, FALSE, stopName.data());
    if (!handles.ready || !handles.stop)
        return false;

    std::wstring command;
    if (!makeChildCommand(command, readyName.data(), stopName.data(), processId, mode))
        return false;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    return CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                          nullptr, nullptr, &startup, &handles.child) != FALSE;
}

int runHookChild(const wchar_t* readyName, const wchar_t* stopName,
                 DWORD scratchProcess, const ProbeMode& mode)
{
    const auto target = st::windows::foregroundFocus();
    const HWND window = reinterpret_cast<HWND>(target.foreground);
    wchar_t name[128]{};
    if (!target || target.process != scratchProcess
        || !GetClassNameW(window, name, static_cast<int>(std::size(name)))
        || std::wstring_view(name) != kWindowClass
        || GetDlgItem(window, 100) != reinterpret_cast<HWND>(target.control))
        return 2;

    auto& registry = st::RuleEngineRegistry::instance();
    registry.registerBuiltins();
    auto engine = registry.create(mode.engineId);
    if (!engine)
        return 2;
    if (mode.vni)
        engine->applyOptions({{"method", "vni"}});

    HANDLE ready = OpenEventW(EVENT_MODIFY_STATE, FALSE, readyName);
    HANDLE stop = OpenEventW(SYNCHRONIZE, FALSE, stopName);
    if (!ready || !stop) {
        if (ready)
            CloseHandle(ready);
        if (stop)
            CloseHandle(stop);
        return 2;
    }

    int exitCode = 0;
    try {
        std::atomic_bool failed{false};
        st::HookService hook(target);
        hook.setEngine(std::move(engine));
        hook.setEnabled(true);
        hook.setStatusCallback([ready, &failed](st::HookService::Status status) {
            if (status.state == st::HookService::State::Running)
                SetEvent(ready);
            else if (status.state == st::HookService::State::Failed)
                failed.store(true, std::memory_order_release);
        });

        if (!hook.start()) {
            hook.stop();
            CloseHandle(ready);
            CloseHandle(stop);
            return 3;
        }

        const ULONGLONG deadline = GetTickCount64() + kChildMaxMs;
        bool stopped = false;
        while (GetTickCount64() < deadline) {
            if (WaitForSingleObject(stop, 50) == WAIT_OBJECT_0) {
                stopped = true;
                break;
            }
            if (failed.load(std::memory_order_acquire) || st::windows::foregroundFocus() != target) {
                exitCode = 4;
                break;
            }
        }
        if (!stopped && exitCode == 0)
            exitCode = 5;
        hook.stop();
    } catch (...) {
        exitCode = 6;
    }

    CloseHandle(ready);
    CloseHandle(stop);
    return exitCode;
}

bool waitForHookReady(const Handles& handles)
{
    const HANDLE waits[] = {handles.ready, handles.child.hProcess};
    const DWORD result = WaitForMultipleObjects(2, waits, FALSE, kReadyMaxMs);
    if (result == WAIT_OBJECT_0)
        return WaitForSingleObject(handles.child.hProcess, 0) == WAIT_TIMEOUT;
    return false;
}

using TypeResult = probe::Result;

TypeResult sendProbeKey(const ScratchWindow& scratch, WORD key, DWORD flags, probe::Modifiers modifiers)
{
    if (!scratchOwnsFocus(scratch))
        return TypeResult::FocusLost;
    if (!capsLockIsOff())
        return TypeResult::CapsLockOn;
    if (!noCommandModifierHeld())
        return TypeResult::ModifierHeld;
    return probe::sendKey(key, flags, modifiers, [&] { return scratchOwnsFocus(scratch); }, SendInput);
}

TypeResult sendCharacter(const ScratchWindow& scratch, wchar_t character)
{
    if (character == 0x16 || character == 0x1a)
        return sendProbeKey(scratch, character == 0x16 ? 'V' : 'Z', 0, probe::Modifiers::CtrlAlt);

    const HKL layout = GetKeyboardLayout(0);
    const SHORT mapping = character == L'\n' ? VK_RETURN
                        : character == L'\b' ? VK_BACK
                        : character == 0x1b ? VK_ESCAPE
                        : character == kEndKey ? VK_END
                        : VkKeyScanExW(character, layout);
    if (mapping == -1)
        return TypeResult::UnsupportedKey;
    const BYTE modifiers = HIBYTE(static_cast<WORD>(mapping));
    if ((modifiers & ~1u) != 0)
        return TypeResult::UnsupportedKey;

    const WORD key = LOBYTE(static_cast<WORD>(mapping));
    const DWORD flags = character == kEndKey ? KEYEVENTF_EXTENDEDKEY : 0;
    return sendProbeKey(scratch, key, flags, modifiers ? probe::Modifiers::Shift : probe::Modifiers::None);
}

TypeResult typeText(const ScratchWindow& scratch, std::wstring_view text, DWORD delayMs)
{
    for (wchar_t character : text) {
        const TypeResult result = sendCharacter(scratch, character);
        if (result != TypeResult::Success)
            return result;
        Sleep(delayMs);
        if (!scratchOwnsFocus(scratch))
            return TypeResult::FocusLost;
        if (!capsLockIsOff())
            return TypeResult::CapsLockOn;
    }
    return TypeResult::Success;
}

std::wstring readEditText(HWND edit)
{
    const int length = GetWindowTextLengthW(edit);
    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    const int copied = GetWindowTextW(edit, text.data(), length + 1);
    text.resize(static_cast<std::size_t>(std::max(copied, 0)));
    return text;
}

enum class DrainResult { Match, Timeout, FocusLost };

DrainResult waitForExpectedText(const ScratchWindow& scratch, std::wstring_view expected)
{
    const ULONGLONG deadline = GetTickCount64() + kDrainMaxMs;
    while (GetTickCount64() < deadline) {
        if (!scratchOwnsFocus(scratch))
            return DrainResult::FocusLost;
        if (readEditText(scratch.edit) == expected)
            return DrainResult::Match;
        Sleep(25);
    }
    if (!scratchOwnsFocus(scratch))
        return DrainResult::FocusLost;
    return readEditText(scratch.edit) == expected ? DrainResult::Match : DrainResult::Timeout;
}

void printTotals(int checks, int failures)
{
    log(false,L"%d checks, %d failure(s)\n", checks, failures);
}

bool resetScratch(const ScratchWindow& scratch)
{
    // Navigation ends the current word. Escape may instead restore its raw
    // keys and leave a literal word active, leaking state into the next case.
    if (sendProbeKey(scratch, VK_END, KEYEVENTF_EXTENDEDKEY, probe::Modifiers::None) != TypeResult::Success)
        return false;
    Sleep(10);
    if (!scratchOwnsFocus(scratch))
        return false;
    return SetWindowTextW(scratch.edit, L"") && scratchOwnsFocus(scratch);
}

bool runSample(const ScratchWindow& scratch, const Sample& sample, int& checks)
{
    ++checks;
    const TypeResult typed = typeText(scratch, sample.raw, sample.delayMs);
    if (typed != TypeResult::Success) {
        if (typed == TypeResult::FocusLost)
            log(true, L"SKIP: focus left the probe window before completing %ls.\n", sample.name);
        else if (typed == TypeResult::CapsLockOn)
            log(true, L"SKIP: CapsLock turned on during %ls.\n", sample.name);
        else if (typed == TypeResult::ModifierHeld)
            log(true, L"SKIP: Shift, Ctrl, or Alt was held during %ls.\n", sample.name);
        else if (typed == TypeResult::UnsupportedKey)
            log(true, L"SKIP: the current keyboard layout cannot produce a key in %ls with Shift only.\n", sample.name);
        else
            log(true, L"FAIL: SendInput could not send a key in %ls.\n", sample.name);
        return false;
    }

    const DrainResult drained = waitForExpectedText(scratch, sample.expected);
    if (drained == DrainResult::FocusLost) {
        log(true, L"SKIP: focus left the probe window while waiting for %ls edits.\n",
                      sample.name);
        return false;
    }
    if (drained == DrainResult::Timeout) {
        log(true, L"FAIL: %ls text mismatch.\n", sample.name);
        return false;
    }
    log(false,L"PASS: %ls\n", sample.name);
    return true;
}

int runParentProbe(const ProbeMode& mode)
{
    ScratchWindow scratch;
    if (!createScratchWindow(scratch, GetModuleHandleW(nullptr))) {
        log(true, L"FAIL: could not create the private scratch window.\n");
        printTotals(0, 1);
        return 1;
    }
    if (!acquireFocus(scratch)) {
        log(true, L"SKIP: Windows did not grant focus to the probe scratch field.\n");
        printTotals(0, 1);
        return 2;
    }
    if (!capsLockIsOff()) {
        log(true, L"SKIP: CapsLock is on; turn it off and rerun the probe.\n");
        printTotals(0, 1);
        return 2;
    }

    Handles handles;
    if (!launchHookChild(handles, mode)) {
        log(true, L"SKIP: could not start the hidden hook child process.\n");
        printTotals(0, 1);
        return 2;
    }
    if (!waitForHookReady(handles)) {
        DWORD childCode = 0;
        GetExitCodeProcess(handles.child.hProcess, &childCode);
        log(true, L"SKIP: the child hook did not report Running (exit %lu).\n", childCode);
        printTotals(0, 1);
        return 2;
    }

    scratch.hookChild = handles.child.hProcess;
    const auto samples = probe::samplesFor(mode);

    int checks = 0;
    int failures = 0;
    for (std::size_t i = 0; i < samples.size(); ++i) {
        if (i > 0 && !resetScratch(scratch)) {
            log(true, L"SKIP: focus changed while resetting the scratch field.\n");
            ++failures;
            break;
        }
        if (!scratchOwnsFocus(scratch)) {
            log(true, L"SKIP: focus left the probe window before typing.\n");
            ++failures;
            break;
        }
        if (!runSample(scratch, samples[i], checks)) {
            ++failures;
            break;
        }
    }

    if (!mode.flag.empty()) {
        printTotals(checks, failures);
        return failures == 0 && checks == static_cast<int>(samples.size()) ? 0 : 1;
    }

    const auto [stressRaw, stressExpected] = probe::stressLine();
    if (failures == 0 && !resetScratch(scratch)) {
        log(true, L"SKIP: focus changed while resetting for repeated-line stress.\n");
        ++failures;
    }
    if (failures == 0 && scratchOwnsFocus(scratch)) {
        const Sample stress{L"20x mixed-language line at 0 ms", stressRaw,
                            stressExpected, 0};
        if (!runSample(scratch, stress, checks))
            ++failures;
    }

    printTotals(checks, failures);
    return failures == 0 && checks == static_cast<int>(samples.size()) + 1 ? 0 : 1;
}

} // namespace

int probeMain(int argc, char* argv[])
{
    if ((argc == 5 || argc == 6) && std::string_view(argv[1]) == "--hook") {
        const ProbeMode* mode = findMode(argc == 6 ? argv[5] : "");
        const std::string_view process(argv[4]);
        DWORD scratchProcess = 0;
        const auto end = process.data() + process.size();
        const auto parsed = std::from_chars(process.data(), end, scratchProcess);
        if (!mode || parsed.ec != std::errc{} || parsed.ptr != end || scratchProcess == 0)
            return 2;
        const std::wstring ready = widenAscii(argv[2]);
        const std::wstring stop = widenAscii(argv[3]);
        return runHookChild(ready.c_str(), stop.c_str(), scratchProcess, *mode);
    }
    const ProbeMode* mode = argc == 1 ? findMode("")
                          : argc == 2 && argv[1][0] != '\0' ? findMode(argv[1])
                                                          : nullptr;
    if (!mode) {
        log(true, L"Usage: schnellertype_hook_probe.exe [--vni | --vi | --vi-en | --vi-en-vni | --fr | --es\n"
                  L"       | --auto-de-en | --auto-fr-en | --auto-es-en | --auto-european]\n"
                  L"Experimental: --auto-multilingual\n");
        return 2;
    }
    return runParentProbe(*mode);
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    int argc = 0;
    auto arguments = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!arguments)
        return 2;
    std::vector<std::string> strings;
    for (int i = 0; i < argc; ++i) {
        const int size = WideCharToMultiByte(CP_UTF8, 0, arguments[i], -1, nullptr, 0, nullptr, nullptr);
        std::string value(static_cast<std::size_t>(size), '\0');
        WideCharToMultiByte(CP_UTF8, 0, arguments[i], -1, value.data(), size, nullptr, nullptr);
        value.pop_back();
        strings.push_back(std::move(value));
    }
    LocalFree(arguments);
    std::vector<char*> pointers;
    for (auto& value : strings)
        pointers.push_back(value.data());
    return probeMain(argc, pointers.data());
}
