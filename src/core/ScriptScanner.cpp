#include "ScriptScanner.hpp"

namespace ModOrigins
{
namespace
{
constexpr std::size_t MinLiteral = 5;
constexpr std::size_t MaxLiteral = 120;

bool IsNameChar(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' ||
           c == ' ' || c == '&' || c == '+' || c == '-';
}

bool IsName(std::string_view text)
{
    if (text.size() < MinLiteral || text.size() > MaxLiteral)
    {
        return false;
    }
    for (const char c : text)
    {
        if (!IsNameChar(c))
        {
            return false;
        }
    }
    return true;
}
}

bool CreatesRecords(std::string_view source)
{
    for (const std::string_view call : {"CloneRecord", "CreateRecord"})
    {
        for (auto pos = source.find(call); pos != std::string_view::npos; pos = source.find(call, pos + 1))
        {
            const auto next = source.find_first_not_of(" \t\r\n", pos + call.size());
            if (next != std::string_view::npos && source[next] == '(')
            {
                return true;
            }
        }
    }
    return false;
}

void ForEachNameLiteral(std::string_view source, bool isLua, const std::function<void(std::string_view)>& callback)
{
    const std::string_view lineComment = isLua ? "--" : "//";
    const std::string_view blockOpen = isLua ? "--[[" : "/*";
    const std::string_view blockClose = isLua ? "]]" : "*/";

    std::size_t i = 0;
    while (i < source.size())
    {
        const auto rest = source.substr(i);
        const char c = source[i];

        if (rest.starts_with(blockOpen))
        {
            const auto end = source.find(blockClose, i + blockOpen.size());
            i = end == std::string_view::npos ? source.size() : end + blockClose.size();
        }
        else if (rest.starts_with(lineComment))
        {
            const auto end = source.find('\n', i);
            i = end == std::string_view::npos ? source.size() : end + 1;
        }
        else if (c == '"' || (isLua && c == '\''))
        {
            const auto begin = ++i;
            while (i < source.size() && source[i] != c && source[i] != '\n')
            {
                i += source[i] == '\\' ? 2 : 1;
            }
            if (i >= source.size())
            {
                break;
            }
            if (source[i] == c)
            {
                if (const auto literal = source.substr(begin, i - begin); IsName(literal))
                {
                    callback(literal);
                }
            }
            ++i;
        }
        else
        {
            ++i;
        }
    }
}
}
