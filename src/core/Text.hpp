#pragma once

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>

namespace ModOrigins
{
inline std::string ToLowerAscii(std::string_view text)
{
    std::string out(text);
    for (auto& c : out)
    {
        if (c >= 'A' && c <= 'Z')
        {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return out;
}

inline std::string ToUpperAscii(std::string_view text)
{
    std::string out(text);
    for (auto& c : out)
    {
        if (c >= 'a' && c <= 'z')
        {
            c = static_cast<char>(c - 'a' + 'A');
        }
    }
    return out;
}

inline std::string ToUtf8(const std::filesystem::path& path)
{
    const auto text = path.generic_u8string();
    return {reinterpret_cast<const char*>(text.data()), text.size()};
}

inline std::filesystem::path FromUtf8(std::string_view text)
{
    return {std::u8string(reinterpret_cast<const char8_t*>(text.data()), text.size())};
}

inline std::optional<std::string> ReadTextFile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
    {
        return std::nullopt;
    }

    const auto size = static_cast<std::streamoff>(file.tellg());
    if (size < 0)
    {
        return std::nullopt;
    }

    std::string data(static_cast<std::size_t>(size), '\0');
    file.seekg(0);
    file.read(data.data(), size);
    data.resize(static_cast<std::size_t>(file.gcount()));

    if (data.starts_with("\xEF\xBB\xBF"))
    {
        data.erase(0, 3);
    }
    return data;
}
}
