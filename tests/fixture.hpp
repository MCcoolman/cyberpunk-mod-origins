#pragma once

#include "../src/core/OriginIndex.hpp"
#include "../src/core/Text.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <string>
#include <vector>

inline void Write(const std::filesystem::path& path, const std::string& text)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

/// A tiny tweakdb.bin that holds nothing but records
inline void WriteTweakDB(const std::filesystem::path& path, std::initializer_list<const char*> names)
{
    const auto count = static_cast<std::uint32_t>(names.size());
    const std::uint32_t header[8] = {0x0BB1DB47, 8, 4, 0, 32, 32, 32 + 4 + 12 * count, 0};
    std::string data(reinterpret_cast<const char*>(header), sizeof(header));
    data.append(reinterpret_cast<const char*>(&count), 4);
    for (const auto* name : names)
    {
        const std::uint64_t id = ModOrigins::MakeRecordId(name) | (0xABCDEFull << 40); // the offset bytes must be ignored
        const std::uint32_t type = 1;
        data.append(reinterpret_cast<const char*>(&id), 8);
        data.append(reinterpret_cast<const char*>(&type), 4);
    }
    Write(path, data);
}

/// Mod folders as Mod Organizer 2 creates them
inline void WriteModOrganizerMods(const std::filesystem::path& mods)
{
    Write(mods / "Black Chrome/meta.ini", "[General]\r\ngameName=cyberpunk2077\r\nmodid=16031\r\nrepository=Nexus\r\n\r\n"
                                          "[installedFiles]\r\n1\\modid=1\r\n");
    Write(mods / "Black Chrome/r6/tweaks/Chrome/a.yaml", "Items.Chrome:\n  $base: Items.Vanilla\n  displayName: x\n");
    Write(mods / "Main File/meta.ini", "[General]\nmodid=777\n");
    Write(mods / "Main File/r6/tweaks/b.yaml", "Items.Generic:\n  $base: Items.Vanilla\n  displayName: x\n");
    Write(mods / ModOrigins::FromUtf8("M\xC3\xBCller's Mod") / "meta.ini", "[General]\nmodid=0\n");
    Write(mods / ModOrigins::FromUtf8("M\xC3\xBCller's Mod") / "r6/tweaks/Chrome/c.yaml", "Items.NoId:\n  $base: Items.Vanilla\n  displayName: x\n");
    Write(mods / "Rooted/meta.ini", "[General]\nmodid=888\n");
    Write(mods / "Rooted/Root/r6/tweaks/d.yaml", "Items.Rooted:\n  $base: Items.Vanilla\n  displayName: x\n");
    Write(mods / "Scripted/meta.ini", "[General]\nmodid=999\n");
    Write(mods / "Scripted/bin/x64/plugins/cyber_engine_tweaks/mods/s/init.lua",
          "TweakDB:CloneRecord('Items.FromScript', 'Items.Vanilla')");
}

/// Expects the mods above, and Items.Manual from r6/tweaks/Manual in the game folder. Returns what is wrong.
inline std::vector<std::string> CheckModOrganizerMods(const ModOrigins::OriginIndex& index)
{
    struct Expected
    {
        const char* record;
        const char* mod;
        std::uint32_t id;
    };
    std::vector<std::string> errors;
    for (const auto& [record, mod, id] : {Expected{"Items.Chrome", "Black Chrome", 16031}, {"Items.Generic", "Nexus mod 777", 777},
                                          {"Items.NoId", "M\xC3\xBCller's Mod", 0}, {"Items.Rooted", "Rooted", 888},
                                          {"Items.FromScript", "Scripted", 999}, {"Items.Manual", "Manual", 0}})
    {
        const auto result = index.Find(record);
        if (!result.mod || result.mod->name != mod || result.mod->nexusId != id)
        {
            errors.push_back(std::string(record) + ": expected " + mod + " " + std::to_string(id) + ", got " +
                             (result.mod ? result.mod->name + " " + std::to_string(result.mod->nexusId) : "nothing"));
        }
    }
    if (index.Stats().modOrganizerFiles != 5)
    {
        errors.push_back("files from MO2: " + std::to_string(index.Stats().modOrganizerFiles));
    }
    return errors;
}
