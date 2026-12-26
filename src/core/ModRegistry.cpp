#include "ModRegistry.hpp"
#include "Text.hpp"

#include <algorithm>
#include <charconv>
#include <regex>

#include <nlohmann/json.hpp>

namespace ModOrigins
{
namespace
{
constexpr bool IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

std::string_view Trim(std::string_view text)
{
    constexpr std::string_view Junk = " \t-_";
    const auto first = text.find_first_not_of(Junk);
    if (first == std::string_view::npos)
    {
        return {};
    }
    return text.substr(first, text.find_last_not_of(Junk) - first + 1);
}

std::uint32_t ToId(std::string_view text)
{
    std::uint32_t value = 0;
    std::from_chars(text.data(), text.data() + text.size(), value);
    return value;
}

/// Turns the name of an uploaded file into something close to the name of the mod:
///   "CyberwareStacking 1.7.1" -> "CyberwareStacking", "Zenitex Pads - Main File" -> "Zenitex Pads"
std::string CleanName(std::string_view raw)
{
    using std::regex;
    constexpr auto Flags = regex::ECMAScript | regex::icase | regex::optimize;
    static const regex s_rules[] = {
        regex(R"(\.(zip|7z|rar)$)", Flags),
        regex(R"([ _-]*[\(\[][^\(\)\[\]]*\d\.\d[^\(\)\[\]]*[\)\]]$)", Flags),           // "(for 2.51)"
        regex(R"([ _-]+\(?fomod\)?$)", Flags),
        regex(R"(^\d{1,2}\. +)", Flags),                                                    // "2. Name"
        regex(R"(^\d\.\d+ only[ _]-[ _])", Flags),                                          // "2.51 ONLY - Name"
        regex(R"([ _-]+(v|ver|version)?[ ._-]?\d+(\.\d+)+[a-z]?$)", Flags),                // "v1.2.3"
        regex(R"([ _]-[ _]main( files?)?([ _]-[ _](aio|all in one))?$)", Flags),
        regex(R"([ _]main (mod|files?)$)", Flags),
        regex(R"(^main files?[ _]-[ _])", Flags),
    };

    const std::string original(Trim(raw));
    auto name = original;
    for (const auto& rule : s_rules)
    {
        const auto shorter = std::string(Trim(std::regex_replace(name, rule, "")));
        if (shorter.size() >= 3)
        {
            name = shorter;
        }
    }
    return name;
}

/// "Main File", "Core Files", "v0.1": says nothing about the mod
bool IsGenericName(const std::string& name)
{
    static const std::regex s_generic(
        R"(^((main|core|optional|full|default|mod|all|new|latest|update|the)[ _-]*)*(files?|mod|version|update|archive)?[ _-]*v?[\d ._-]*$)",
        std::regex::ECMAScript | std::regex::icase);
    return std::regex_match(name, s_generic);
}

/// Value of a key in an .ini file as written by Qt. Empty if it's missing.
std::string_view IniValue(std::string_view text, std::string_view section, std::string_view key)
{
    std::string_view current;
    while (!text.empty())
    {
        const auto end = std::min(text.find('\n'), text.size());
        auto line = text.substr(0, end);
        text.remove_prefix(std::min(end + 1, text.size()));
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
        {
            line.remove_suffix(1);
        }

        if (line.starts_with('[') && line.ends_with(']'))
        {
            current = line.substr(1, line.size() - 2);
        }
        else if (current == section && line.starts_with(key) && line.substr(key.size()).starts_with('='))
        {
            return line.substr(key.size() + 1);
        }
    }
    return {};
}

ParsedSource MakeSource(const std::string& rawName, std::uint32_t id)
{
    auto name = CleanName(rawName);
    if (id != 0 && IsGenericName(name))
    {
        name = "Nexus mod " + std::to_string(id);
    }
    return {std::move(name), id};
}
}

ParsedSource ParseVortexSource(std::string_view source)
{
    // Name-<id>-<version parts>-<unix time>[+variant]
    // IDs with three or more digits are tried first, because names can end in things like "3-7-25".
    static const std::regex s_classic(R"(^(.+?)-(\d{3,6})-(?:.*-)?\d{9,10}(?:\D.*)?$)");
    static const std::regex s_classicShortId(R"(^(.+?)-(\d{2})-(?:.*-)?\d{9,10}(?:\D.*)?$)");
    // Name <id> <version> <date>T<time>Z <code>
    static const std::regex s_modern(R"(^(.+) (\d{2,6}) \S+ \d{4}-\d{2}-\d{2}T.*$)");

    const std::string text(source);
    std::smatch match;

    if (std::regex_match(text, match, s_modern) || std::regex_match(text, match, s_classic) ||
        std::regex_match(text, match, s_classicShortId))
    {
        return MakeSource(match[1].str(), ToId(match[2].str()));
    }

    return MakeSource(text, 0);
}

std::size_t ModRegistry::LoadVortexManifests(const std::filesystem::path& gameDir)
{
    std::size_t files = 0;
    std::error_code error;

    for (const auto& entry : std::filesystem::directory_iterator(gameDir, error))
    {
        const auto fileName = ToLowerAscii(ToUtf8(entry.path().filename()));
        if (!fileName.starts_with("vortex.deployment") || !fileName.ends_with(".json"))
        {
            continue;
        }

        const auto text = ReadTextFile(entry.path());
        if (!text)
        {
            continue;
        }

        const auto json = nlohmann::json::parse(*text, nullptr, false);
        if (json.is_discarded() || !json.is_object() || !json.contains("files") || !json["files"].is_array())
        {
            continue;
        }

        for (const auto& file : json["files"])
        {
            if (!file.is_object())
            {
                continue;
            }

            auto path = ToLowerAscii(file.value("relPath", std::string{}));
            auto source = file.value("source", std::string{});
            if (path.empty() || source.empty())
            {
                continue;
            }

            std::ranges::replace(path, '\\', '/');
            m_byFile[std::move(path)] = Add(source, ParseVortexSource(source));
            ++files;
        }
    }

    return files;
}

std::size_t ModRegistry::LoadNames(const std::filesystem::path& file)
{
    const auto text = ReadTextFile(file);
    if (!text)
    {
        return 0;
    }

    const auto json = nlohmann::json::parse(*text, nullptr, false, true);
    if (json.is_discarded() || !json.is_object())
    {
        return 0;
    }

    std::size_t count = 0;
    for (const auto& [key, value] : json.items())
    {
        const auto id = ToId(key);
        if (id != 0 && value.is_string())
        {
            m_names[id] = value.get<std::string>();
            ++count;
        }
    }

    for (auto& mod : m_mods)
    {
        if (const auto it = m_names.find(mod.nexusId); it != m_names.end())
        {
            mod.name = it->second;
        }
    }

    return count;
}

ModIndex ModRegistry::Resolve(std::string_view relativePath, std::string_view root)
{
    if (const auto it = m_byFile.find(ToLowerAscii(relativePath)); it != m_byFile.end())
    {
        return it->second;
    }

    auto rest = relativePath.substr(std::min(root.size(), relativePath.size()));
    while (rest.starts_with('/'))
    {
        rest.remove_prefix(1);
    }

    auto name = rest.substr(0, rest.find('/'));
    if (name.size() == rest.size()) // the file sits directly in the root folder
    {
        name = name.substr(0, name.rfind('.'));
    }

    return Add(std::string(name), {std::string(name), 0});
}

std::optional<ModIndex> ModRegistry::ResolveModOrganizerFolder(std::filesystem::path folder)
{
    const auto [cached, isNew] = m_byFolder.try_emplace(ToUtf8(folder));
    if (!isNew)
    {
        return cached->second;
    }

    auto meta = ReadTextFile(folder / "meta.ini");
    if (!meta && ToLowerAscii(ToUtf8(folder.filename())) == "root") // <mod>/Root/..., used by the Root Builder plugin
    {
        folder = folder.parent_path();
        meta = ReadTextFile(folder / "meta.ini");
    }
    if (!meta) // for example the "overwrite" folder
    {
        return std::nullopt;
    }

    auto id = ToId(IniValue(*meta, "General", "modid"));
    if (const auto repository = IniValue(*meta, "General", "repository"); !repository.empty() && repository != "Nexus")
    {
        id = 0;
    }

    const auto name = ToUtf8(folder.filename());
    cached->second = Add("mo2:" + ToUtf8(folder), MakeSource(name, id));
    return cached->second;
}

ModIndex ModRegistry::Add(std::string source, ParsedSource parsed)
{
    const auto [it, isNew] = m_bySource.try_emplace(source, static_cast<ModIndex>(m_mods.size()));
    if (isNew)
    {
        if (const auto name = m_names.find(parsed.nexusId); name != m_names.end())
        {
            parsed.name = name->second;
        }
        m_mods.push_back({std::move(source), std::move(parsed.name), parsed.nexusId});
    }
    return it->second;
}
}
