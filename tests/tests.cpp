#include "../src/core/ModRegistry.hpp"
#include "../src/core/OriginIndex.hpp"
#include "../src/core/ScriptScanner.hpp"
#include "../src/core/TweakScanner.hpp"
#include "fixture.hpp"

#include <cstdio>
#include <fstream>
#include <map>
#include <string>

using namespace ModOrigins;

namespace
{
int g_failed = 0;

#define CHECK(condition)                                                                                               \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(condition))                                                                                              \
        {                                                                                                              \
            std::printf("FAILED %s:%d  %s\n", __FILE__, __LINE__, #condition);                                         \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (false)

void Source(const char* source, const char* name, unsigned id)
{
    const auto parsed = ParseVortexSource(source);
    if (parsed.name != name || parsed.nexusId != id)
    {
        std::printf("FAILED %s -> '%s' %u\n", source, parsed.name.c_str(), parsed.nexusId);
        ++g_failed;
    }
}

void TestSources()
{
    Source("Black Chrome - Cyberware Expansion by Phoenicia4-15759-1-5-2-1728561126",
           "Black Chrome - Cyberware Expansion by Phoenicia4", 15759);
    Source("Black Chrome 16031 1.1.5 2026-10-25T17-28Z AgoGgiicg", "Black Chrome", 16031);
    Source("AMM Facial Expressions Overhaul 3-7-25-20108-1-1-1741364811", "AMM Facial Expressions Overhaul 3-7-25", 20108);
    Source("CyberwareStacking 1.7.1 34319 1.7.1 2026-12-25T19-57Z ebPkbzBRS", "CyberwareStacking", 34319);
    Source("LCC_2.0.zip-5489-2-1-0-1724317144", "LCC", 5489);
    Source("Judy Tattoos Removal-913-1-0-1610577671", "Judy Tattoos Removal", 913);
    Source("Extra Iconics 15889 2.3.2 2026-11-05T23-09Z 4rpqrKQlI+Default", "Extra Iconics", 15889);
    Source("Old Mod-42-1-0-1610577671", "Old Mod", 42);
    Source("Main File 35290 1.4.0 2026-12-22T11-59Z UQrhQSivY", "Nexus mod 35290", 35290);
    Source("Core Files-16955-1-1-2-1729349111", "Nexus mod 16955", 16955);
    Source("v0.1-9496-0-1-1700000000", "Nexus mod 9496", 9496);
    Source("MAIN FILE - OTK SOCKS-22058-3-1778185174", "OTK SOCKS", 22058);
    Source("Valentino Holsters - Main File-18100-1-0-1700000000", "Valentino Holsters", 18100);
    Source("Accessory and Jewelry collection - Main File - AiO-24327-1-01-1757000000", "Accessory and Jewelry collection", 24327);
    Source("Chain Jewelry - Main-15861-1-2-1757000000", "Chain Jewelry", 15861);
    Source("Feather earrings main mod-11128-1-1757000000", "Feather earrings", 11128);
    Source("2.51 ONLY - Enter Blackwall 35785 1.0 2026-10-25T17-28Z abc", "Enter Blackwall", 35785);
    Source("2. R35 nomad 20237 1.0 2026-10-25T17-28Z abc", "R35 nomad", 20237);
    Source("10 New Quickhacks 31125 1.0 2026-10-25T17-28Z abc", "10 New Quickhacks", 31125);
    Source("Dual Wielding Fix (2.5) 36738 1.0.2 2026-12-09T05-28Z NEnvE3d8K", "Dual Wielding Fix", 36738);
    Source("Core Rework-777-1-0-1700000000", "Core Rework", 777);
    Source("more body meshes", "more body meshes", 0);
}

void TestYaml()
{
    std::vector<TweakEntry> entries;
    std::string error;
    CHECK(ReadYamlTweak("$props: AutoFlats\n"
                        "Items.a_$(color)_${size}:\n"
                        "  $instances: &list\n"
                        "    - { color: red, size: xl }\n"
                        "    - { color: blue }\n"
                        "  $base: Items.Base_$(color)\n"
                        "Items.b_$(color):\n"
                        "  $instances: *list\n"
                        "  $type: gamedataItem_Record\n"
                        "  tags: [ !append Foo ]\n"
                        "Items.c.quality: Quality.Legendary\n",
                        entries, error));
    CHECK(entries.size() == 5);
    if (entries.size() == 5)
    {
        CHECK(entries[0].name == "Items.a_red_xl" && entries[0].base == "Items.Base_red" && entries[0].isGroup);
        CHECK(entries[1].name == "Items.a_blue_");
        CHECK(entries[2].name == "Items.b_red" && entries[2].hasType);
        CHECK(entries[4].name == "Items.c.quality" && !entries[4].isGroup);
    }
    CHECK(!ReadYamlTweak("a: [", entries, error) && !error.empty());
}

void TestRedTweak()
{
    std::vector<TweakEntry> entries;
    ReadRedTweak("package Character\nusing RTDB, Crowds // comment {\n\nBase : Parent\n{\n fk< A >[] list = [ \"x{\" ];\n"
                 " inner = { a = 1; };\n}\n/* Hidden { } */\nOther { }\nThird : Items.Full { }",
                 entries);
    CHECK(entries.size() == 3);
    if (entries.size() == 3)
    {
        CHECK(entries[0].name == "Character.Base" && entries[0].base == "Character.Parent");
        CHECK(entries[1].name == "Character.Other" && entries[1].base.empty());
        CHECK(entries[2].base == "Items.Full");
    }
}

void TestScripts()
{
    std::string found;
    ForEachNameLiteral("a('Items.One') -- 'Items.Two'\n--[[ 'Items.Three' ]] b(\"Items.Four\") c('no/name') d('it\\'s me')", true,
                       [&](std::string_view name) { found += std::string(name) + ";"; });
    CHECK(found == "Items.One;Items.Four;");
    CHECK(CreatesRecords("TweakDB:CloneRecord ('a', 'b')"));
    CHECK(!CreatesRecords("-- uses CloneRecord somewhere"));

    found.clear();
    const auto collect = [&](std::string_view record, std::string_view property) {
        found += std::string(record) + ">" + std::string(property) + ";";
    };
    ForEachChangedRecord("TweakDB:SetFlat('Items.A.price', 1) TweakDB:SetFlats( \"Items.Bcd\", {})\n"
                         "-- TweakDB:SetFlat('Items.C.price', 1)\nTweakDB:GetFlat('Items.D.price') sell('Items.Efg')",
                         true, collect);
    CHECK(found == "Items.A>price;Items.Bcd>;");
    found.clear();
    ForEachChangedRecord("TweakDBManager.SetFlat(t\"Items.A.price\", 1); let x = t\"Items.B.price\";", false, collect);
    CHECK(found == "Items.A>price;");
}

void TestIndex()
{
    const auto dir = std::filesystem::temp_directory_path() / "mod-origins-test";
    std::filesystem::remove_all(dir);

    WriteTweakDB(dir / "r6/cache/tweakdb.bin",
                 {"Items.Vanilla", "Items.VanillaTwo", "Items.VanillaTwo_inline1", "Items.VanillaThree"});

    Write(dir / "vortex.deployment.json",
          R"({"files":[
            {"relPath":"r6\\tweaks\\A\\a.yaml","source":"Mod A-1111-1-0-1700000000"},
            {"relPath":"r6\\tweaks\\b.yaml","source":"Main File 2222 1.0 2026-10-25T17-28Z abc"},
            {"relPath":"bin\\x64\\plugins\\cyber_engine_tweaks\\mods\\c\\init.lua","source":"Mod C-3333-1-0-1700000000"},
            {"relPath":"bin\\x64\\plugins\\cyber_engine_tweaks\\mods\\shop\\init.lua","source":"Shop-4444-1-0-1700000000"}
          ]})");
    Write(dir / "r6/tweaks/A/a.yaml", "Items.LongNameFromA:\n  $base: Items.Vanilla\n  displayName: A\nItems.VanillaTwo.price: 5\n");
    Write(dir / "r6/tweaks/b.yaml", "Items.LongNameFromA:\n  $base: Items.Vanilla\n  price: 1\nItems.Vanilla:\n  quality: Quality.Rare\n");
    Write(dir / "r6/tweaks/Manual Mod/x.yaml", "Items.FromManual:\n  $base: Items.Vanilla\n  icon: x\n");
    Write(dir / "r6/tweaks/Store/s.yaml",
          "Items.CopyOfVanilla:\n  $base: Items.VanillaThree\n  quality: Quality.Epic\n"
          "Items.CopyOfCopy:\n  $base: Items.CopyOfVanilla\n"
          "Items.CopyOfA:\n  $base: Items.LongNameFromA\n"
          "Items.CopyRenamed:\n  $base: Items.VanillaThree\n"
          "Items.OwnItem:\n  $base: Items.VanillaThree\n  displayName: Own\n"
          "Items.OwnItemTwo:\n  $base: Items.OwnItem\n"
          "Items.Placeholder:\n  $base: Items.VanillaThree\n"
          "Items.PlaceholderCopy:\n  $base: Items.Placeholder\n"
          "Items.LongNameFromA:\n  $base: Items.VanillaThree\n");
    Write(dir / "r6/tweaks/Weapons/w.yaml", "Items.Placeholder:\n  $base: Items.VanillaThree\n  displayName: Real\n");
    Write(dir / "bin/x64/plugins/cyber_engine_tweaks/mods/c/init.lua",
          "TweakDB:CloneRecord(id .. '', 'Items.Vanilla') local names = {'Items.ScriptItemC'} "
          "TweakDB:SetFlat('Items.VanillaTwo_inline1.value', 1) TweakDB:SetFlat('Items.CopyRenamed.displayName', 1)");
    Write(dir / "bin/x64/plugins/cyber_engine_tweaks/mods/shop/init.lua", "sell('Items.ScriptItemC', 'Items.ShopOnlyItem')");
    Write(dir / "names.json", R"({"2222": "Real Name"})");

    OriginIndex index;
    CHECK(index.Build({dir, {dir / "names.json"}, {}}, [](const std::string& line) { std::printf("  %s\n", line.c_str()); }));

    const auto a = index.Find("Items.LongNameFromA");
    CHECK(a.origin == Origin::Certain && a.mod && a.mod->name == "Mod A" && a.mod->nexusId == 1111);
    CHECK(a.changedBy.size() == 1 && a.changedBy[0]->name == "Real Name");

    const auto vanilla = index.Find(MakeRecordId("Items.Vanilla"));
    CHECK(vanilla.origin == Origin::Vanilla && !vanilla.mod && vanilla.changedBy.size() == 1);
    CHECK(index.Find("Items.VanillaTwo").changedBy.size() == 2);

    const auto manual = index.Find("Items.FromManual");
    CHECK(manual.mod && manual.mod->name == "Manual Mod" && manual.mod->nexusId == 0);

    // Changed in a tweak, and in the inline record by a script
    CHECK(index.Find("Items.VanillaTwo").changedBy[1]->name == "Mod C");

    // Copies name the original
    for (const auto* name : {"Items.CopyOfVanilla", "Items.CopyOfCopy"})
    {
        const auto copy = index.Find(name);
        CHECK(copy.origin == Origin::Vanilla && !copy.mod && copy.copiedBy && copy.copiedBy->name == "Store");
    }
    const auto copyOfA = index.Find("Items.CopyOfA");
    CHECK(copyOfA.origin == Origin::Certain && copyOfA.mod && copyOfA.mod->name == "Mod A" && copyOfA.copiedBy);
    for (const auto* name : {"Items.OwnItem", "Items.OwnItemTwo", "Items.CopyRenamed", "Items.LongNameFromA"})
    {
        CHECK(index.Find(name).origin == Origin::Certain && !index.Find(name).copiedBy);
    }
    const auto placeholder = index.Find("Items.Placeholder");
    CHECK(placeholder.mod && placeholder.mod->name == "Weapons" && !placeholder.copiedBy && placeholder.changedBy.empty());
    const auto placeholderCopy = index.Find("Items.PlaceholderCopy");
    CHECK(placeholderCopy.mod && placeholderCopy.mod->name == "Weapons" && placeholderCopy.copiedBy);
    CHECK(index.Stats().copies == 4);

    const auto script = index.Find("Items.ScriptItemC");
    CHECK(script.origin == Origin::Probable && script.mod && script.mod->name == "Mod C");
    CHECK(index.Find("Items.ScriptItemC_Recipe").origin == Origin::Probable);
    CHECK(index.Find("Items.ShopOnlyItem").origin == Origin::Unknown);

    CHECK(index.Find("Items.LongNameFromA.itemPartPreset$BDA70DA2").origin == Origin::Certain);
    CHECK(index.Find("Items.LongNameFromA_inline3").origin == Origin::Certain);
    CHECK(index.Find("Items.Vanilla.itemPartPreset$BDA70DA2").origin == Origin::Unknown);
    CHECK(index.Find("Items.LongNameFromAbc").origin == Origin::Unknown);

    std::filesystem::remove_all(dir);
}

/// The virtual file system itself is tested in mo2.cpp. This covers what we make of the real paths.
void TestModOrganizer()
{
    const auto dir = std::filesystem::temp_directory_path() / "mod-origins-mo2";
    std::filesystem::remove_all(dir);
    const auto game = dir / "game";
    WriteTweakDB(game / "r6/cache/tweakdb.bin", {"Items.Vanilla"});
    WriteModOrganizerMods(dir / "mods");

    // The game sees all files in its own folder
    std::map<std::filesystem::path, std::filesystem::path> real;
    for (const auto& mod : std::filesystem::directory_iterator(dir / "mods"))
    {
        const auto root = std::filesystem::exists(mod.path() / "Root") ? mod.path() / "Root" : mod.path();
        for (const auto& file : std::filesystem::recursive_directory_iterator(root))
        {
            if (file.is_regular_file() && file.path().filename() != "meta.ini")
            {
                const auto target = game / file.path().lexically_relative(root);
                std::filesystem::create_directories(target.parent_path());
                std::filesystem::copy_file(file.path(), target);
                real[target.lexically_normal()] = file.path();
            }
        }
    }
    Write(game / "r6/tweaks/Manual/m.yaml", "Items.Manual:\n  $base: Items.Vanilla\n  icon: x\n");

    OriginIndex index;
    const auto realPath = [&](const std::filesystem::path& file) {
        const auto it = real.find(file.lexically_normal());
        return it == real.end() ? file : it->second;
    };
    CHECK(index.Build({game, {}, realPath}, [](const std::string&) {}));
    for (const auto& error : CheckModOrganizerMods(index))
    {
        std::printf("FAILED %s\n", error.c_str());
        ++g_failed;
    }
    std::filesystem::remove_all(dir);
}
}

int main()
{
    TestSources();
    TestYaml();
    TestRedTweak();
    TestScripts();
    TestIndex();
    TestModOrganizer();
    std::printf(g_failed ? "%d checks failed\n" : "All checks passed\n", g_failed);
    return g_failed ? 1 : 0;
}
