#include "Api.hpp"
#include "Runtime.hpp"

#include <array>
#include <fstream>
#include <map>

#include <RED4ext/Scripting/Natives/gamedataTweakDBRecord.hpp>

#define MODORIGINS_STR2(x) #x
#define MODORIGINS_STR(x) MODORIGINS_STR2(x)
#define MODORIGINS_VERSION                                                                                             \
    MODORIGINS_STR(MODORIGINS_VERSION_MAJOR)                                                                           \
    "." MODORIGINS_STR(MODORIGINS_VERSION_MINOR) "." MODORIGINS_STR(MODORIGINS_VERSION_PATCH)

namespace ModOrigins::Api
{
namespace
{
/// Record name, if the game or a tool like CET knows it. Empty otherwise.
std::string RecordName(Red::TweakDBID id)
{
    Red::CString name;
    if (!Red::CallStatic("gamedataTDBIDHelper", "ToStringDEBUG", name, id))
    {
        return {};
    }

    std::string text(name.c_str());
    return text.empty() || text.front() == '<' ? std::string{} : text;
}

Result Lookup(const OriginIndex& index, Red::TweakDBID id, std::string* nameOut = nullptr)
{
    auto result = index.Find(NormalizeRecordId(id.value));
    if (result.origin == Origin::Unknown)
    {
        const auto name = RecordName(id);
        // Only trust names that really belong to this ID
        if (!name.empty() && MakeRecordId(name) == NormalizeRecordId(id.value))
        {
            result = index.Find(name);
        }
        if (nameOut)
        {
            *nameOut = name;
        }
    }
    return result;
}

struct Counter
{
    std::array<std::size_t, 4> byOrigin{};
    std::size_t copies{0};
    std::size_t changed{0};
};
}

bool Facade::IsReady()
{
    return Runtime::Get().IsReady();
}

ModOriginInfo Facade::Find(Red::TweakDBID id)
{
    ModOriginInfo info;
    const auto* index = Runtime::Get().Index();
    if (!index || !id.IsValid())
    {
        return info;
    }

    const auto result = Lookup(*index, id);
    info.status = static_cast<ModOriginStatus>(result.origin);
    if (result.mod)
    {
        info.modName = result.mod->name.c_str();
        info.nexusId = result.mod->nexusId;
    }
    if (result.copiedBy)
    {
        info.copiedBy = result.copiedBy->name.c_str();
        info.copiedById = result.copiedBy->nexusId;
    }
    for (const auto* mod : result.changedBy)
    {
        info.changedBy.PushBack(mod->name.c_str());
    }
    return info;
}

bool Facade::WriteReport()
{
    const auto& runtime = Runtime::Get();
    if (!runtime.IsReady())
    {
        return false;
    }

    std::ofstream file(runtime.PluginDir() / L"report.txt", std::ios::trunc);
    if (!file)
    {
        return false;
    }

    file << "Where Is This From? (ModOrigins) " << MODORIGINS_VERSION << "\n\n";
    for (const auto& message : runtime.Messages())
    {
        file << message << '\n';
    }

    const auto* index = runtime.Index();
    if (!index)
    {
        file << "The index could not be built.\n";
        return false;
    }

    const auto& stats = index->Stats();
    file << "Vanilla records:      " << stats.vanillaRecords << '\n'
         << "Files in Vortex list: " << stats.deployedFiles << '\n'
         << "Files from MO2:       " << stats.modOrganizerFiles << '\n'
         << "Mods:                 " << stats.mods << '\n'
         << "Tweak files:          " << stats.tweakFiles << " (" << stats.brokenTweakFiles << " skipped)\n"
         << "Records from tweaks:  " << stats.recordsFromTweaks << " (" << stats.recordsWithSeveralMods
         << " defined by several mods)\n"
         << "Script files:         " << stats.scriptFiles << " (" << stats.scriptMods << " mods create records)\n"
         << "Changed by scripts:   " << stats.changedByScripts << " records\n"
         << "Build time:           " << static_cast<long long>(stats.milliseconds) << " ms, in the background\n\n";

    // Same record types as in the reference measurement
    constexpr const char* Types[] = {
        "gamedataItem_Record",           "gamedataWeaponItem_Record", "gamedataClothing_Record",
        "gamedataGrenade_Record",        "gamedataConsumableItem_Record", "gamedataGadget_Record",
        "gamedataItemRecipe_Record",     "gamedataRecipeItem_Record", "gamedataVehicle_Record",
    };

    auto* rtti = Red::CRTTISystem::Get();
    auto* database = Red::TweakDB::Get();
    Counter items;
    Counter vehicles;
    std::map<std::string, std::size_t> mods;
    std::vector<std::string> unknown;

    for (const auto* typeName : Types)
    {
        auto* type = rtti->GetClass(typeName);
        Red::DynArray<Red::Handle<Red::IScriptable>> records;
        if (!type || !database->TryGetRecordsByType(type, records))
        {
            continue;
        }

        auto& counter = std::string_view(typeName) == "gamedataVehicle_Record" ? vehicles : items;
        for (const auto& handle : records)
        {
            const auto* record = reinterpret_cast<const Red::gamedataTweakDBRecord*>(handle.instance);
            if (!record)
            {
                continue;
            }

            std::string name;
            const auto result = Lookup(*index, record->recordID, &name);
            ++(result.copiedBy ? counter.copies : counter.byOrigin[static_cast<std::size_t>(result.origin)]);
            counter.changed += result.changedBy.empty() ? 0 : 1;

            if (const auto* mod = result.copiedBy ? result.copiedBy : result.mod)
            {
                ++mods[mod->name + " (" + std::to_string(mod->nexusId) + ")"];
            }
            else if (result.origin == Origin::Unknown)
            {
                unknown.push_back(name.empty() ? "id " + std::to_string(NormalizeRecordId(record->recordID.value)) : name);
            }
        }
    }

    const auto print = [&](const char* title, const Counter& counter) {
        file << title << "vanilla " << counter.byOrigin[1] << ", certain " << counter.byOrigin[2] << ", probable "
             << counter.byOrigin[3] << ", copies " << counter.copies << ", unknown " << counter.byOrigin[0] << ", changed by mods " << counter.changed
             << '\n';
    };
    print("Items:    ", items);
    print("Vehicles: ", vehicles);

    file << "\nUnknown:\n";
    for (const auto& name : unknown)
    {
        file << "  " << name << '\n';
    }

    file << "\nItems and vehicles per mod:\n";
    for (const auto& [name, count] : mods)
    {
        file << "  " << count << '\t' << name << '\n';
    }
    return true;
}

Red::CString Facade::Version()
{
    return MODORIGINS_VERSION;
}
}
