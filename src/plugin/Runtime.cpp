#include "Runtime.hpp"
#include "VirtualFiles.hpp"

#include <windows.h>

namespace ModOrigins
{
namespace
{
std::filesystem::path ModulePath(HMODULE module)
{
    std::wstring buffer(1024, L'\0');
    while (true)
    {
        const auto size = GetModuleFileNameW(module, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (size < buffer.size())
        {
            buffer.resize(size);
            return buffer;
        }
        buffer.resize(buffer.size() * 2);
    }
}

HMODULE ThisModule()
{
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&ThisModule), &module);
    return module;
}
}

Runtime& Runtime::Get()
{
    static Runtime s_runtime;
    return s_runtime;
}

void Runtime::Start()
{
    m_pluginDir = ModulePath(ThisModule()).parent_path();
    m_index = std::make_unique<OriginIndex>();
    m_worker = std::thread([this] { Build(); });
}

void Runtime::Stop()
{
    if (m_worker.joinable())
    {
        m_worker.join();
    }
}

void Runtime::Build()
{
    try
    {
        // <game>/bin/x64/Cyberpunk2077.exe
        Options options;
        options.gameDir = ModulePath(nullptr).parent_path().parent_path().parent_path();
        options.nameFiles = {m_pluginDir / L"names.json", m_pluginDir / L"names.user.json"};
        if (IsModOrganizerActive())
        {
            options.realPath = RealPath;
        }

        m_valid = m_index->Build(options, [this](const std::string& line) { m_messages.push_back(line); });
    }
    catch (const std::exception& exception)
    {
        m_messages.push_back(std::string("Error: ") + exception.what());
    }
    catch (...)
    {
        m_messages.emplace_back("Error: unknown exception");
    }

    m_ready.store(true, std::memory_order_release);
}
}
