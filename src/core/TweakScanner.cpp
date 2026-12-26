#include "TweakScanner.hpp"
#include "Text.hpp"

#include <algorithm>
#include <unordered_map>

#include <yaml-cpp/yaml.h>

namespace ModOrigins
{
namespace
{
using Attributes = std::unordered_map<std::string, std::string>;

/// Replaces $(name) and ${name}. Unknown attributes become empty, like in TweakXL.
std::string Expand(const std::string& input, const Attributes& attributes)
{
    std::string out;
    std::size_t pos = 0;

    while (pos < input.size())
    {
        const auto mark = input.find('$', pos);
        if (mark == std::string::npos || mark + 1 >= input.size())
        {
            break;
        }

        const char open = input[mark + 1];
        if (open != '(' && open != '{')
        {
            out.append(input, pos, mark + 1 - pos);
            pos = mark + 1;
            continue;
        }

        const auto close = input.find(open == '(' ? ')' : '}', mark);
        if (close == std::string::npos)
        {
            break;
        }

        out.append(input, pos, mark - pos);
        if (const auto it = attributes.find(input.substr(mark + 2, close - mark - 2)); it != attributes.end())
        {
            out.append(it->second);
        }
        pos = close + 1;
    }

    out.append(input, pos);
    return out;
}

std::string ScalarOf(const YAML::Node& node)
{
    return node.IsDefined() && node.IsScalar() ? node.Scalar() : std::string{};
}

bool IsTweakFile(const std::filesystem::path& path)
{
    const auto extension = path.extension();
    return extension == ".yaml" || extension == ".yml" || extension == ".tweak";
}

bool IsIdentifier(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}
}

bool IsMinorProperty(std::string_view property)
{
    constexpr std::string_view Minor[] = {
        "buyPrice",      "canDrop",       "nextUpgradeItem",      "quality",            "scaleToPlayer", "scaleToPlayerInStash",
        "sellPrice",     "sideUpgradeItem", "statModifierGroups", "statModifiers",      "tags",
    };
    return std::ranges::find(Minor, property) != std::end(Minor);
}

std::vector<TweakFile> ListTweakFiles(const std::filesystem::path& gameDir)
{
    const auto root = gameDir / "r6" / "tweaks";
    std::vector<TweakFile> first;
    std::vector<TweakFile> second;
    std::vector<TweakFile> last;
    std::error_code error;

    auto it = std::filesystem::recursive_directory_iterator(
        root, std::filesystem::directory_options::follow_directory_symlink |
                  std::filesystem::directory_options::skip_permission_denied,
        error);

    for (const auto end = std::filesystem::recursive_directory_iterator(); !error && it != end; it.increment(error))
    {
        std::error_code entryError;
        if (!it->is_regular_file(entryError) || !IsTweakFile(it->path()))
        {
            continue;
        }

        TweakFile file{it->path(), "r6/tweaks/" + ToUtf8(it->path().lexically_relative(root))};

        // Same markers as in TweakXL's TweakImporter
        const auto marker = ToUtf8(it->path().filename()).front();
        auto& target = std::string_view("_#$!").find(marker) != std::string_view::npos ? first
                       : marker == '^'                                                 ? last
                                                                                       : second;
        target.push_back(std::move(file));
    }

#ifndef _WIN32
    // NTFS lists folders alphabetically and ignores case. Do the same elsewhere, so that tests see the same order.
    const auto byName = [](const TweakFile& a, const TweakFile& b) {
        return std::ranges::lexicographical_compare(
            std::filesystem::path(ToUpperAscii(a.relativePath)), std::filesystem::path(ToUpperAscii(b.relativePath)));
    };
    std::ranges::sort(first, byName);
    std::ranges::sort(second, byName);
    std::ranges::sort(last, byName);
#endif

    first.insert(first.end(), std::make_move_iterator(second.begin()), std::make_move_iterator(second.end()));
    first.insert(first.end(), std::make_move_iterator(last.begin()), std::make_move_iterator(last.end()));
    return first;
}

bool ReadTweakFile(const std::filesystem::path& path, std::vector<TweakEntry>& entries, std::string& error)
{
    const auto text = ReadTextFile(path);
    if (!text)
    {
        error = "cannot be opened";
        return false;
    }

    if (path.extension() == ".tweak")
    {
        ReadRedTweak(*text, entries);
        return true;
    }

    return ReadYamlTweak(*text, entries, error);
}

bool ReadYamlTweak(const std::string& text, std::vector<TweakEntry>& entries, std::string& error)
{
    try
    {
        const auto root = YAML::Load(text);
        if (!root.IsMap())
        {
            return true;
        }

        for (const auto& item : root)
        {
            const auto& key = item.first.Scalar();
            const auto& node = item.second;

            // File attributes such as $props, but not templates such as $(name)
            if (key.empty() || (key[0] == '$' && !key.starts_with("$(") && !key.starts_with("${")))
            {
                continue;
            }

            if (!node.IsMap())
            {
                entries.push_back({key, {}, false, false, IsMinorProperty(std::string_view(key).substr(key.rfind('.') + 1))});
                continue;
            }

            const auto base = ScalarOf(node["$base"]);
            const auto hasType = node["$type"].IsDefined();
            const auto instances = node["$instances"];
            const auto isMinor = std::all_of(node.begin(), node.end(), [](const auto& property) {
                const auto name = ScalarOf(property.first);
                return name.starts_with('$') || IsMinorProperty(name);
            });
            const auto isEmpty = std::all_of(node.begin(), node.end(), [](const auto& property) {
                return ScalarOf(property.first).starts_with('$');
            });

            if (!instances.IsDefined() || !instances.IsSequence())
            {
                entries.push_back({key, base, hasType, true, isMinor, isEmpty});
                continue;
            }

            for (const auto& instance : instances)
            {
                Attributes attributes;
                if (instance.IsMap())
                {
                    for (const auto& attribute : instance)
                    {
                        if (attribute.second.IsScalar())
                        {
                            attributes[attribute.first.Scalar()] = attribute.second.Scalar();
                        }
                    }
                }
                entries.push_back({Expand(key, attributes), Expand(base, attributes), hasType, true, isMinor, isEmpty});
            }
        }
        return true;
    }
    catch (const std::exception& exception)
    {
        error = exception.what();
        return false;
    }
}

void ReadRedTweak(const std::string& text, std::vector<TweakEntry>& entries)
{
    std::string package;
    std::vector<std::string> words; // tokens of the current top level statement
    int depth = 0;
    std::size_t i = 0;

    const auto qualify = [&](const std::string& name) {
        return package.empty() || name.find('.') != std::string::npos ? name : package + "." + name;
    };

    while (i < text.size())
    {
        const char c = text[i];

        if (c == '/' && i + 1 < text.size() && text[i + 1] == '/')
        {
            i = std::min(text.find('\n', i), text.size());
        }
        else if (c == '/' && i + 1 < text.size() && text[i + 1] == '*')
        {
            const auto end = text.find("*/", i + 2);
            i = end == std::string::npos ? text.size() : end + 2;
        }
        else if (c == '"')
        {
            for (++i; i < text.size() && text[i] != '"'; ++i)
            {
                i += text[i] == '\\' ? 1 : 0;
            }
            ++i;
        }
        else if (c == '{' || c == '[')
        {
            // Name { ... }  or  Name : Parent { ... }
            if (depth == 0 && c == '{' && !words.empty())
            {
                const auto hasBase = words.size() >= 3 && words[words.size() - 2] == ":";
                const auto& name = hasBase ? words[words.size() - 3] : words.back();
                if (name != ":")
                {
                    entries.push_back({qualify(name), hasBase ? qualify(words.back()) : "", false, true});
                }
                words.clear();
            }
            ++depth;
            ++i;
        }
        else if (c == '}' || c == ']')
        {
            depth = std::max(0, depth - 1);
            ++i;
        }
        else if (depth > 0)
        {
            ++i;
        }
        else if (c == ';')
        {
            words.clear();
            ++i;
        }
        else if (c == ':')
        {
            words.emplace_back(":");
            ++i;
        }
        else if (IsIdentifier(c))
        {
            const auto begin = i;
            while (i < text.size() && (IsIdentifier(text[i]) || text[i] == '.'))
            {
                ++i;
            }
            words.push_back(text.substr(begin, i - begin));

            if (words.size() >= 2 && words[words.size() - 2] == "package")
            {
                package = words.back();
                words.clear();
            }
        }
        else
        {
            ++i;
        }
    }
}
}
