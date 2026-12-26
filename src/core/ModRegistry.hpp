#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace ModOrigins
{
using ModIndex = std::uint32_t;

struct Mod
{
    std::string source;       // Vortex staging folder name, MO2 mod folder, or the folder/file name for manual installs
    std::string name;         // What the player gets to see
    std::uint32_t nexusId{0}; // 0 = unknown
};

struct ParsedSource
{
    std::string name;
    std::uint32_t nexusId{0};
};

/// Splits a Vortex staging folder name into mod name and Nexus ID. Two formats are in use:
///   "Black Chrome - Cyberware Expansion-15759-1-5-2-1728561126"
///   "Black Chrome 16031 1.1.5 2026-10-25T17-28Z AgoGgiicg"
ParsedSource ParseVortexSource(std::string_view source);

/// Knows which mod every deployed file belongs to.
class ModRegistry
{
public:
    /// Reads all vortex.deployment*.json files in the game folder. Returns the number of files listed.
    std::size_t LoadVortexManifests(const std::filesystem::path& gameDir);

    /// Reads a { "nexusId": "display name" } file. Later files win.
    std::size_t LoadNames(const std::filesystem::path& file);

    /// Mod that owns a file. Falls back to the first folder (or file name) below `root` for files
    /// that no mod manager knows about. Both paths are relative to the game folder and use '/'.
    ModIndex Resolve(std::string_view relativePath, std::string_view root);

    /// Mod that is stored in a mod folder of Mod Organizer 2. Empty if the folder isn't one.
    std::optional<ModIndex> ResolveModOrganizerFolder(std::filesystem::path folder);

    const Mod& Get(ModIndex index) const { return m_mods[index]; }
    std::size_t Count() const { return m_mods.size(); }

private:
    ModIndex Add(std::string source, ParsedSource parsed);

    std::vector<Mod> m_mods;
    std::unordered_map<std::string, ModIndex> m_bySource;
    std::unordered_map<std::string, ModIndex> m_byFile; // lower case, '/'
    std::unordered_map<std::string, std::optional<ModIndex>> m_byFolder;
    std::unordered_map<std::uint32_t, std::string> m_names;
};
}
