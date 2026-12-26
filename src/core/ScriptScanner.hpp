#pragma once

#include <functional>
#include <string>
#include <string_view>

namespace ModOrigins
{
/// True if the source calls CloneRecord(...) or CreateRecord(...), i.e. adds its own TweakDB records.
bool CreatesRecords(std::string_view source);

/// Calls `callback` for every string literal outside of comments that could be a record name.
void ForEachNameLiteral(std::string_view source, bool isLua, const std::function<void(std::string_view)>& callback);
}
