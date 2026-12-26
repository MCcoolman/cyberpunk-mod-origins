#pragma once

#include "RecordId.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace ModOrigins
{
/// IDs of all records the unmodded game ships with, read from r6/cache/tweakdb[_ep1].bin.
class VanillaDatabase
{
public:
    bool Load(const std::filesystem::path& gameDir, std::string& error);
    bool LoadFile(const std::filesystem::path& file, std::string& error);

    bool Contains(RecordId id) const;
    std::size_t Count() const { return m_ids.size(); }

private:
    std::vector<RecordId> m_ids; // sorted
};
}
