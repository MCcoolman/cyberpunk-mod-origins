// Runs the index inside the virtual file system that Mod Organizer 2 uses.
//   mod-origins-mo2 <path to usvfs_x64.dll>
#include "../src/core/OriginIndex.hpp"
#include "../src/core/VirtualFiles.hpp"
#include "fixture.hpp"

#include <windows.h>

#include <cstdio>
#include <string>

using namespace ModOrigins;

namespace
{
// The few functions of usvfs that are needed to start a process in it
using InitLogging = void(WINAPI*)(bool);
using CreateParameters = void*(__cdecl*)();
using SetInstanceName = void(__cdecl*)(void*, const char*);
using SetLogLevel = void(__cdecl*)(void*, std::uint8_t);
using CreateVFS = BOOL(WINAPI*)(const void*);
using LinkDirectory = BOOL(WINAPI*)(LPCWSTR, LPCWSTR, unsigned int);
using CreateProcessHooked = BOOL(WINAPI*)(LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES, BOOL, DWORD, LPVOID,
                                          LPCWSTR, LPSTARTUPINFOW, LPPROCESS_INFORMATION);
using GetLogMessages = bool(WINAPI*)(LPSTR, size_t, bool);
using DisconnectVFS = void(WINAPI*)();

constexpr unsigned int LinkRecursive = 8;

template<typename T>
T Load(HMODULE module, const char* name)
{
    const auto function = reinterpret_cast<T>(reinterpret_cast<void*>(GetProcAddress(module, name)));
    if (!function)
    {
        std::printf("Missing function: %s\n", name);
        std::exit(2);
    }
    return function;
}

/// Runs where the game would run
int Child(const std::filesystem::path& game)
{
    const auto file = game / "r6/tweaks/Chrome/a.yaml";
    std::printf("MO2 active: %d\nVirtual: %s\nReal:    %s\n", IsModOrganizerActive(), ToUtf8(file).c_str(),
                ToUtf8(RealPath(file)).c_str());
    if (!IsModOrganizerActive() || !std::filesystem::exists(file))
    {
        std::printf("FAILED not running in the virtual file system\n");
        return 1;
    }

    OriginIndex index;
    if (!index.Build({game, {}, RealPath}, [](const std::string& line) { std::printf("  %s\n", line.c_str()); }))
    {
        return 1;
    }
    const auto errors = CheckModOrganizerMods(index);
    for (const auto& error : errors)
    {
        std::printf("FAILED %s\n", error.c_str());
    }
    std::printf(errors.empty() ? "All checks passed\n" : "");
    std::fflush(stdout);
    return errors.empty() ? 0 : 1;
}

int Parent(const wchar_t* self, const wchar_t* library)
{
    const auto dir = std::filesystem::temp_directory_path() / "mod-origins-usvfs";
    std::filesystem::remove_all(dir);
    const auto game = dir / "game";
    WriteTweakDB(game / "r6/cache/tweakdb.bin", {"Items.Vanilla"});
    Write(game / "r6/tweaks/Manual/m.yaml", "Items.Manual:\n  $base: Items.Vanilla\n  icon: x\n");
    WriteModOrganizerMods(dir / "mods");

    const auto module = LoadLibraryExW(library, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!module)
    {
        std::printf("Cannot load usvfs: %lu\n", GetLastError());
        return 2;
    }

    Load<InitLogging>(module, "usvfsInitLogging")(false);
    auto* parameters = Load<CreateParameters>(module, "usvfsCreateParameters")();
    Load<SetInstanceName>(module, "usvfsSetInstanceName")(parameters, "mod_origins_test");
    Load<SetLogLevel>(module, "usvfsSetLogLevel")(parameters, 2);
    if (!Load<CreateVFS>(module, "usvfsCreateVFS")(parameters))
    {
        std::printf("Cannot create the virtual file system: %lu\n", GetLastError());
        return 2;
    }

    const auto link = Load<LinkDirectory>(module, "usvfsVirtualLinkDirectoryStatic");
    for (const auto& mod : std::filesystem::directory_iterator(dir / "mods"))
    {
        const auto source = std::filesystem::exists(mod.path() / "Root") ? mod.path() / "Root" : mod.path();
        if (!link(source.c_str(), game.c_str(), LinkRecursive))
        {
            std::printf("Cannot link %s: %lu\n", ToUtf8(source).c_str(), GetLastError());
            return 2;
        }
    }

    auto command = L"\"" + std::wstring(self) + L"\" --child \"" + game.wstring() + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process{};
    std::fflush(stdout);

    DWORD result = 2;
    if (Load<CreateProcessHooked>(module, "usvfsCreateProcessHooked")(self, command.data(), nullptr, nullptr, TRUE, 0, nullptr,
                                                                      nullptr, &startup, &process))
    {
        if (WaitForSingleObject(process.hProcess, 60'000) == WAIT_OBJECT_0)
        {
            GetExitCodeProcess(process.hProcess, &result);
        }
        else
        {
            std::printf("FAILED timeout\n");
            TerminateProcess(process.hProcess, 2);
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    else
    {
        std::printf("Cannot start the process: %lu\n", GetLastError());
    }

    if (result != 0)
    {
        char message[4096];
        for (int i = 0; i < 100 && Load<GetLogMessages>(module, "usvfsGetLogMessages")(message, sizeof(message), false); ++i)
        {
            std::printf("  usvfs: %s\n", message);
        }
    }
    Load<DisconnectVFS>(module, "usvfsDisconnectVFS")();
    std::printf("Exit code %lu\n", result);
    return static_cast<int>(result);
}
}

int wmain(int argc, wchar_t** argv)
{
    if (argc == 3 && std::wstring(argv[1]) == L"--child")
    {
        return Child(argv[2]);
    }
    if (argc != 2)
    {
        std::printf("Usage: mod-origins-mo2 <path to usvfs_x64.dll>\n");
        return 2;
    }

    std::wstring self(32768, L'\0');
    self.resize(GetModuleFileNameW(nullptr, self.data(), static_cast<DWORD>(self.size())));
    const std::filesystem::path library = std::filesystem::absolute(argv[1]);
    return Parent(self.c_str(), library.c_str());
}
