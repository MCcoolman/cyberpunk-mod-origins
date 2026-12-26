#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace ModOrigins
{
/// One top level entry of a tweak file, after templates have been expanded.
struct TweakEntry
{
    std::string name;
    std::string base;        // $base, or the parent of a .tweak group
    bool hasType{false};     // $type is present
    bool isGroup{false};     // map node; anything else assigns a single property
    bool isMinor{false};     // sets nothing that gives the record a look, name or function of its own
    bool isEmpty{false};     // sets nothing at all
};

struct TweakFile
{
    std::filesystem::path path;
    std::string relativePath; // to the game folder, '/'
};

/// True for properties such as price or stats. A clone that only sets these is still the same item to the player.
bool IsMinorProperty(std::string_view property);

/// Lists tweak files in the order in which TweakXL reads them.
std::vector<TweakFile> ListTweakFiles(const std::filesystem::path& gameDir);

/// Parses a .yaml/.yml/.tweak file. Returns false and fills `error` if the file is broken.
bool ReadTweakFile(const std::filesystem::path& path, std::vector<TweakEntry>& entries, std::string& error);

bool ReadYamlTweak(const std::string& text, std::vector<TweakEntry>& entries, std::string& error);
void ReadRedTweak(const std::string& text, std::vector<TweakEntry>& entries);
}
