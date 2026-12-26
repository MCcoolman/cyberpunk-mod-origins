#pragma once

#include "ModRegistry.hpp"
#include "RecordId.hpp"
#include "VanillaDatabase.hpp"

#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ModOrigins
{
enum class Origin : std::uint8_t
{
    Unknown = 0,  // Added by a mod, but we cannot tell which one
    Vanilla = 1,  // Part of the base game
    Certain = 2,  // Defined in a tweak file of the mod
    Probable = 3, // Found by name in the scripts of the mod
};

struct Result
{
    Origin origin{Origin::Unknown};
    const Mod* mod{nullptr};           // Set for Certain and Probable
    std::vector<const Mod*> changedBy; // Other mods that change the same record

    // Set if the record is only a copy of another one, such as the items of store mods. The fields above then
    // describe the original, and this is the mod that made the copy.
    const Mod* copiedBy{nullptr};
};

struct Options
{
    std::filesystem::path gameDir;
    std::vector<std::filesystem::path> nameFiles;

    /// Set for Mod Organizer 2: returns where a file is really stored, see VirtualFiles.hpp
    std::function<std::filesystem::path(const std::filesystem::path&)> realPath;
};

struct Statistics
{
    std::size_t vanillaRecords{0};
    std::size_t deployedFiles{0};
    std::size_t modOrganizerFiles{0};
    std::size_t mods{0};
    std::size_t tweakFiles{0};
    std::size_t brokenTweakFiles{0};
    std::size_t recordsFromTweaks{0};
    std::size_t recordsWithSeveralMods{0};
    std::size_t copies{0};
    std::size_t changedByScripts{0};
    std::size_t scriptFiles{0};
    std::size_t scriptMods{0};
    std::size_t scriptNames{0};
    double milliseconds{0};
};

/// Answers "which mod does this record come from?". Build once, then read from any thread.
class OriginIndex
{
public:
    using Log = std::function<void(const std::string&)>;

    bool Build(const Options& options, const Log& log);

    /// Lookup by ID alone.
    Result Find(RecordId id) const;

    /// Lookup by full record name. Also handles names that are derived from other records.
    Result Find(std::string_view name) const;

    const Statistics& Stats() const { return m_stats; }

private:
    static constexpr ModIndex Ambiguous = ~ModIndex{0};

    void ScanTweaks(const std::filesystem::path& gameDir, const Log& log);
    void ScanScripts(const std::filesystem::path& gameDir);
    ModIndex ResolveMod(const std::filesystem::path& file, std::string_view relativePath, std::string_view root);
    bool Exists(RecordId id) const;
    void AddChange(RecordId id, ModIndex mod);
    void AddChange(std::string_view record, ModIndex mod);
    void AddScriptName(RecordId id, ModIndex mod);
    bool FindScriptMod(RecordId id, ModIndex& mod) const;
    Result Make(Origin origin, ModIndex mod, RecordId id) const;
    Result MakeCreated(RecordId id, ModIndex mod) const;

    std::function<std::filesystem::path(const std::filesystem::path&)> m_realPath;
    std::string m_realGameDir; // lower case
    ModRegistry m_mods;
    VanillaDatabase m_vanilla;
    std::unordered_map<RecordId, ModIndex> m_created;
    std::unordered_map<RecordId, RecordId> m_copies; // copy -> original
    std::unordered_map<RecordId, std::vector<ModIndex>> m_changed;
    std::unordered_map<RecordId, ModIndex> m_scriptNames;
    Statistics m_stats;
};
}
