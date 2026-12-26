#pragma once

#include <filesystem>

namespace ModOrigins
{
/// True if the process runs in the virtual file system of Mod Organizer 2.
bool IsModOrganizerActive();

/// Mod Organizer 2 makes the files of all mods appear in the game folder. Returns where the file is really stored:
/// <mods>/<name of the mod>/... Empty if that can't be told, or on other systems than Windows.
std::filesystem::path RealPath(const std::filesystem::path& file);
}
