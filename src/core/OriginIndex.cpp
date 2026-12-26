#include "OriginIndex.hpp"
#include "ScriptScanner.hpp"
#include "Text.hpp"
#include "TweakScanner.hpp"

#include <algorithm>
#include <chrono>

namespace ModOrigins
{
namespace
{
constexpr std::size_t MinBaseName = 12;

struct ScriptRoot
{
    std::string_view path;
    std::string_view extension;
    bool isLua;
};

constexpr ScriptRoot ScriptRoots[] = {
    {"r6/scripts", ".reds", false},
    {"bin/x64/plugins/cyber_engine_tweaks/mods", ".lua", true},
};

struct ScriptFile
{
    std::filesystem::path path;
    ModIndex mod;
    bool isLua;
};

bool IsHex(std::string_view text)
{
    return std::ranges::all_of(text, [](char c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'); });
}

bool IsNumber(std::string_view text)
{
    return !text.empty() && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; });
}

/// Removes a relative path from the end of a path. Empty if the path doesn't end with it.
std::filesystem::path StripSuffix(const std::filesystem::path& path, std::string_view relative)
{
    auto folder = path;
    auto rest = FromUtf8(relative);
    while (!rest.empty())
    {
        if (ToLowerAscii(ToUtf8(folder.filename())) != ToLowerAscii(ToUtf8(rest.filename())))
        {
            return {};
        }
        folder = folder.parent_path();
        rest = rest.parent_path();
    }
    return folder;
}

/// Name of the record an inline record belongs to, or empty if `name` isn't one.
///   Items.X.itemPartPreset$BDA70DA2  (TweakXL)     -> Items.X
///   Items.X_inline3                  (game, tools) -> Items.X
std::string_view InlineOwner(std::string_view name)
{
    if (const auto mark = name.find('$'); mark != std::string_view::npos)
    {
        const auto hash = name.substr(mark + 1, 8);
        const auto dot = name.rfind('.', mark);
        if (hash.size() == 8 && IsHex(hash) && dot != std::string_view::npos && dot > 0)
        {
            return name.substr(0, dot);
        }
    }

    constexpr std::string_view Inline = "_inline";
    if (const auto mark = name.rfind(Inline); mark != std::string_view::npos && mark > 0 &&
                                              IsNumber(name.substr(mark + Inline.size())))
    {
        return name.substr(0, mark);
    }

    return {};
}
}

bool OriginIndex::Build(const Options& options, const Log& log)
{
    const auto start = std::chrono::steady_clock::now();
    std::string error;

    if (!m_vanilla.Load(options.gameDir, error))
    {
        log("Error: " + error);
        return false;
    }
    m_stats.vanillaRecords = m_vanilla.Count();

    for (const auto& file : options.nameFiles)
    {
        m_mods.LoadNames(file);
    }

    m_stats.deployedFiles = m_mods.LoadVortexManifests(options.gameDir);
    m_realPath = options.realPath;
    if (m_realPath)
    {
        // The tweakdb always belongs to the game
        constexpr std::string_view Database = "r6/cache/tweakdb.bin";
        m_realGameDir = ToLowerAscii(ToUtf8(StripSuffix(m_realPath(options.gameDir / FromUtf8(Database)), Database)));
        log("Running in Mod Organizer 2");
    }
    else if (m_stats.deployedFiles == 0)
    {
        log("No Vortex deployment found, using folder names as mod names");
    }

    ScanTweaks(options.gameDir, log);
    ScanScripts(options.gameDir);

    m_stats.mods = m_mods.Count();
    m_stats.recordsFromTweaks = m_created.size();
    m_stats.scriptNames = m_scriptNames.size();
    m_stats.copies = static_cast<std::size_t>(
        std::ranges::count_if(m_copies, [this](const auto& copy) { return Find(copy.first).copiedBy != nullptr; }));
    m_stats.milliseconds =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    return true;
}

void OriginIndex::ScanTweaks(const std::filesystem::path& gameDir, const Log& log)
{
    std::unordered_set<RecordId> tentative; // Definitions whose base record we don't know
    std::unordered_set<RecordId> shared;
    std::vector<TweakEntry> entries;

    for (const auto& file : ListTweakFiles(gameDir))
    {
        const auto mod = ResolveMod(file.path, file.relativePath, "r6/tweaks");
        std::string error;
        entries.clear();
        ++m_stats.tweakFiles;

        if (!ReadTweakFile(file.path, entries, error))
        {
            ++m_stats.brokenTweakFiles;
            log("Skipped " + file.relativePath + ": " + error);
            continue;
        }

        for (const auto& entry : entries)
        {
            const auto id = MakeRecordId(entry.name);

            if (m_vanilla.Contains(id))
            {
                if (!entry.isEmpty)
                {
                    AddChange(entry.name, mod);
                }
                continue;
            }

            const auto known = m_created.find(id);
            const auto defines = entry.isGroup && (entry.hasType || !entry.base.empty() || file.path.extension() == ".tweak");

            if (defines && (known == m_created.end() || tentative.contains(id)))
            {
                const auto baseIsKnown = entry.hasType || Exists(MakeRecordId(entry.base));
                if (known == m_created.end() || baseIsKnown)
                {
                    m_created[id] = mod;
                    if (entry.isMinor && !entry.hasType && !entry.base.empty())
                    {
                        m_copies[id] = MakeRecordId(entry.base);
                    }
                    else
                    {
                        m_copies.erase(id);
                    }
                }
                baseIsKnown ? tentative.erase(id) : tentative.insert(id).second;
                continue;
            }

            if (known != m_created.end())
            {
                if (known->second != mod && defines && shared.insert(id).second)
                {
                    ++m_stats.recordsWithSeveralMods;
                }
                // Store mods define bare placeholders, in case the mod that the item comes from isn't installed.
                // That mod is the origin, no matter which file is read first.
                if (known->second != mod && defines && !entry.isMinor && m_copies.erase(id) != 0)
                {
                    known->second = mod;
                    continue;
                }
                if (entry.isEmpty)
                {
                    continue;
                }
                if (!entry.isMinor)
                {
                    m_copies.erase(id);
                }
                AddChange(entry.name, mod);
                continue;
            }

            // A single property: Items.X.quality
            if (const auto dot = entry.name.rfind('.'); dot != std::string::npos)
            {
                const auto record = std::string_view(entry.name).substr(0, dot);
                if (!entry.isMinor)
                {
                    m_copies.erase(MakeRecordId(record));
                }
                AddChange(record, mod);
            }
        }
    }
}

void OriginIndex::ScanScripts(const std::filesystem::path& gameDir)
{
    std::vector<ScriptFile> files;
    std::unordered_set<ModIndex> creators;
    std::unordered_set<RecordId> changed;

    for (const auto& root : ScriptRoots)
    {
        const auto dir = gameDir / FromUtf8(root.path);
        std::error_code error;
        auto it = std::filesystem::recursive_directory_iterator(
            dir, std::filesystem::directory_options::skip_permission_denied, error);

        for (const auto end = std::filesystem::recursive_directory_iterator(); !error && it != end; it.increment(error))
        {
            std::error_code entryError;
            if (it->path().extension() != root.extension || !it->is_regular_file(entryError))
            {
                continue;
            }

            const auto relative = std::string(root.path) + "/" + ToUtf8(it->path().lexically_relative(dir));
            const auto mod = ResolveMod(it->path(), relative, root.path);
            files.push_back({it->path(), mod, root.isLua});
            ++m_stats.scriptFiles;

            const auto text = ReadTextFile(it->path());
            if (!text)
            {
                continue;
            }
            if (CreatesRecords(*text))
            {
                creators.insert(mod);
            }
            ForEachChangedRecord(*text, root.isLua, [&](std::string_view record, std::string_view property) {
                const auto id = MakeRecordId(record);
                if (!Exists(id))
                {
                    return;
                }
                if (!IsMinorProperty(property))
                {
                    m_copies.erase(id);
                }
                AddChange(record, mod);
                changed.insert(id);
            });
        }
    }

    // Only mods that create records count. Others, such as stores, just mention the names.
    for (const auto& file : files)
    {
        if (!creators.contains(file.mod))
        {
            continue;
        }

        if (const auto text = ReadTextFile(file.path))
        {
            ForEachNameLiteral(*text, file.isLua, [&](std::string_view name) {
                AddScriptName(MakeRecordId(name), file.mod);
                if (name.find('.') == std::string_view::npos)
                {
                    AddScriptName(MakeRecordId("Items." + std::string(name)), file.mod);
                    AddScriptName(MakeRecordId("Vehicle." + std::string(name)), file.mod);
                }
            });
        }
    }

    m_stats.scriptMods = creators.size();
    m_stats.changedByScripts = changed.size();
}

ModIndex OriginIndex::ResolveMod(const std::filesystem::path& file, std::string_view relativePath, std::string_view root)
{
    if (m_realPath)
    {
        const auto folder = StripSuffix(m_realPath(file), relativePath);
        if (!folder.empty() && ToLowerAscii(ToUtf8(folder)) != m_realGameDir)
        {
            if (const auto mod = m_mods.ResolveModOrganizerFolder(folder))
            {
                ++m_stats.modOrganizerFiles;
                return *mod;
            }
        }
    }
    return m_mods.Resolve(relativePath, root);
}

bool OriginIndex::Exists(RecordId id) const
{
    return m_vanilla.Contains(id) || m_created.contains(id);
}

void OriginIndex::AddChange(RecordId id, ModIndex mod)
{
    auto& mods = m_changed[id];
    if (std::ranges::find(mods, mod) == mods.end())
    {
        mods.push_back(mod);
    }
}

/// Also counts as a change to the record that an inline record belongs to
void OriginIndex::AddChange(std::string_view record, ModIndex mod)
{
    for (; !record.empty(); record = InlineOwner(record))
    {
        AddChange(MakeRecordId(record), mod);
    }
}

void OriginIndex::AddScriptName(RecordId id, ModIndex mod)
{
    const auto [it, isNew] = m_scriptNames.try_emplace(id, mod);
    if (!isNew && it->second != mod)
    {
        it->second = Ambiguous;
    }
}

bool OriginIndex::FindScriptMod(RecordId id, ModIndex& mod) const
{
    const auto it = m_scriptNames.find(id);
    if (it == m_scriptNames.end() || it->second == Ambiguous)
    {
        return false;
    }
    mod = it->second;
    return true;
}

Result OriginIndex::Make(Origin origin, ModIndex mod, RecordId id) const
{
    Result result{origin, mod == Ambiguous ? nullptr : &m_mods.Get(mod), {}};
    if (const auto it = m_changed.find(id); it != m_changed.end())
    {
        for (const auto other : it->second)
        {
            if (other != mod)
            {
                result.changedBy.push_back(&m_mods.Get(other));
            }
        }
    }
    return result;
}

Result OriginIndex::MakeCreated(RecordId id, ModIndex mod) const
{
    auto result = Make(Origin::Certain, mod, id);

    auto original = id;
    for (int depth = 0; depth < 16; ++depth)
    {
        const auto it = m_copies.find(original);
        if (it == m_copies.end())
        {
            break;
        }
        original = it->second;
    }

    if (original != id)
    {
        if (m_vanilla.Contains(original))
        {
            result.copiedBy = result.mod;
            result.origin = Origin::Vanilla;
            result.mod = nullptr;
        }
        else if (const auto it = m_created.find(original); it != m_created.end() && it->second != mod)
        {
            result.copiedBy = result.mod;
            result.mod = &m_mods.Get(it->second);
        }
    }
    return result;
}

Result OriginIndex::Find(RecordId id) const
{
    if (m_vanilla.Contains(id))
    {
        return Make(Origin::Vanilla, Ambiguous, id);
    }
    if (const auto it = m_created.find(id); it != m_created.end())
    {
        return MakeCreated(id, it->second);
    }
    if (ModIndex mod; FindScriptMod(id, mod))
    {
        return Make(Origin::Probable, mod, id);
    }
    return Make(Origin::Unknown, Ambiguous, id);
}

Result OriginIndex::Find(std::string_view name) const
{
    const auto id = MakeRecordId(name);
    if (auto result = Find(id); result.origin != Origin::Unknown)
    {
        return result;
    }

    if (const auto owner = InlineOwner(name); !owner.empty())
    {
        auto result = Find(owner);
        // A mod must have added the inline record, so a vanilla owner doesn't tell us anything.
        return result.origin == Origin::Vanilla && !result.copiedBy ? Make(Origin::Unknown, Ambiguous, id) : result;
    }

    // Variants that scripts derive from another record: Items.X_Recipe -> Items.X.
    // Whole names only. Guessing from arbitrary prefixes blames the wrong mod.
    for (auto end = name.rfind('_'); end != std::string_view::npos && end >= MinBaseName; end = name.rfind('_', end - 1))
    {
        const auto base = MakeRecordId(name.substr(0, end));
        if (const auto it = m_created.find(base); it != m_created.end())
        {
            return Make(Origin::Probable, it->second, id);
        }
        if (ModIndex mod; FindScriptMod(base, mod))
        {
            return Make(Origin::Probable, mod, id);
        }
    }

    return Make(Origin::Unknown, Ambiguous, id);
}
}
