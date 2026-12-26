// Stand-in for RED4ext.dll, so that the plugin can be loaded without the game.
// Logs which game addresses are requested and answers with a function that does nothing.
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace
{
std::uintptr_t DoNothing()
{
    return 0;
}
}

extern "C" __declspec(dllexport) std::uintptr_t RED4ext_ResolveAddress(std::uint32_t hash)
{
    if (const auto* path = std::getenv("MOCK_RED4EXT_LOG"))
    {
        if (auto* file = std::fopen(path, "a"))
        {
            std::fprintf(file, "%u\n", hash);
            std::fclose(file);
        }
    }
    return reinterpret_cast<std::uintptr_t>(&DoNothing);
}
