// Runs the index against a real game folder and an optional record dump (type, hash, length, name).
//   mod-origins-scan <game folder> [names.json] [dump.txt] [unknown.txt]
#include "../src/core/OriginIndex.hpp"
#include "../src/core/VirtualFiles.hpp"

#include <array>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>

using namespace ModOrigins;

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf("Usage: mod-origins-scan <game folder> [names.json] [dump.txt] [unknown.txt]\n");
        return 2;
    }

    OriginIndex index;
    Options options{argv[1], {}, {}};
    if (IsModOrganizerActive())
    {
        options.realPath = RealPath;
    }
    if (argc > 2)
    {
        options.nameFiles.emplace_back(argv[2]);
    }
    if (!index.Build(options, [](const std::string& line) { std::printf("%s\n", line.c_str()); }))
    {
        return 1;
    }

    const auto& s = index.Stats();
    std::printf("vanilla %zu, files %zu, mods %zu, tweaks %zu (%zu broken), records %zu (%zu shared), scripts %zu, "
                "script mods %zu, names %zu, %.0f ms\n",
                s.vanillaRecords, s.deployedFiles, s.mods, s.tweakFiles, s.brokenTweakFiles, s.recordsFromTweaks,
                s.recordsWithSeveralMods, s.scriptFiles, s.scriptMods, s.scriptNames, s.milliseconds);

    if (argc > 3)
    {
        std::ifstream dump(argv[3]);
        std::ofstream unknown(argc > 4 ? argv[4] : "/dev/null");
        std::size_t copies = 0;
        std::size_t changed = 0;
        std::array<std::size_t, 4> byId{};
        std::array<std::size_t, 4> byName{};
        std::map<std::string, std::size_t> perMod;
        std::string line;
        while (std::getline(dump, line))
        {
            if (line.ends_with('\r'))
            {
                line.pop_back();
            }
            std::istringstream columns(line);
            std::string type, hash, length, name;
            std::getline(columns, type, '\t');
            std::getline(columns, hash, '\t');
            std::getline(columns, length, '\t');
            std::getline(columns, name);
            const auto id = ComposeRecordId(static_cast<std::uint32_t>(std::stoll(hash)),
                                            static_cast<std::uint8_t>(std::stoi(length)));
            const auto known = index.Find(id);
            ++(known.copiedBy ? copies : byId[static_cast<int>(known.origin)]);
            changed += known.changedBy.empty() ? 0 : 1;
            const auto result = index.Find(name);
            ++byName[static_cast<int>(result.origin)];
            unknown << name << '\t' << static_cast<int>(result.origin) << '\t' << (result.mod ? result.mod->name : "") << '\t'
                    << (result.copiedBy ? result.copiedBy->name : "") << '\t';
            for (const auto* mod : result.changedBy)
            {
                unknown << mod->name << ';';
            }
            unknown << '\n';
            if (result.mod)
            {
                ++perMod[result.mod->name];
            }
        }
        std::printf("by ID:   unknown %zu, vanilla %zu, certain %zu, probable %zu, copies %zu, changed %zu\n", byId[0], byId[1],
                    byId[2], byId[3], copies, changed);
        std::printf("by name: unknown %zu, vanilla %zu, certain %zu, probable %zu, mods %zu\n", byName[0], byName[1],
                    byName[2], byName[3], perMod.size());
    }
    return 0;
}
