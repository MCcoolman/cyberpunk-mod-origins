#include "VirtualFiles.hpp"

#ifdef _WIN32
#include <windows.h>

#include <psapi.h>

#include <memory>
#include <string>
#endif

namespace ModOrigins
{
#ifdef _WIN32
namespace
{
struct CloseHandleDeleter
{
    void operator()(void* handle) const { CloseHandle(handle); }
};
using UniqueHandle = std::unique_ptr<void, CloseHandleDeleter>;
}

bool IsModOrganizerActive()
{
    return GetModuleHandleW(L"usvfs_x64.dll") != nullptr;
}

std::filesystem::path RealPath(const std::filesystem::path& file)
{
    // Everything that asks for the name of an open file gets the virtual path. The name of a memory mapped file
    // comes from the memory manager instead, which only knows the real one.
    const auto open = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                  nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (open == INVALID_HANDLE_VALUE)
    {
        return {};
    }
    const UniqueHandle handle(open);

    // Fails for empty files, but those don't matter here
    const UniqueHandle mapping(CreateFileMappingW(handle.get(), nullptr, PAGE_READONLY, 0, 0, nullptr));
    if (!mapping)
    {
        return {};
    }

    void* view = MapViewOfFile(mapping.get(), FILE_MAP_READ, 0, 0, 1);
    if (!view)
    {
        return {};
    }
    std::wstring name(4096, L'\0');
    const auto size = K32GetMappedFileNameW(GetCurrentProcess(), view, name.data(), static_cast<DWORD>(name.size()));
    UnmapViewOfFile(view);

    if (size == 0 || size >= name.size())
    {
        return {};
    }
    name.resize(size);

    // \Device\HarddiskVolume3\... has no drive letter, but can be opened with this prefix
    return L"\\\\?\\GLOBALROOT" + name;
}
#else
bool IsModOrganizerActive()
{
    return false;
}

std::filesystem::path RealPath(const std::filesystem::path&)
{
    return {};
}
#endif
}
