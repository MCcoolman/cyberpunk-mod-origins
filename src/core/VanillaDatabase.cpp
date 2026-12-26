#include "VanillaDatabase.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace ModOrigins
{
namespace
{
constexpr std::uint32_t Magic = 0x0BB1DB47;
constexpr std::uint32_t SupportedVersion = 8;
constexpr std::size_t RecordSize = 12; // TweakDBID (8) + type hash (4)

struct Header
{
    std::uint32_t magic;
    std::uint32_t blobVersion;
    std::uint32_t parserVersion;
    std::uint32_t recordsChecksum;
    std::uint32_t flatsOffset;
    std::uint32_t recordsOffset;
    std::uint32_t queriesOffset;
    std::uint32_t groupTagsOffset;
};
static_assert(sizeof(Header) == 32);
}

bool VanillaDatabase::Load(const std::filesystem::path& gameDir, std::string& error)
{
    std::error_code ignored;
    const auto cache = gameDir / "r6" / "cache";
    const auto expansion = cache / "tweakdb_ep1.bin";

    if (std::filesystem::exists(expansion, ignored) && std::filesystem::exists(gameDir / "archive" / "pc" / "ep1", ignored))
    {
        return LoadFile(expansion, error);
    }
    return LoadFile(cache / "tweakdb.bin", error);
}

bool VanillaDatabase::LoadFile(const std::filesystem::path& path, std::string& error)
{
    std::ifstream file(path, std::ios::binary);
    Header header{};
    if (!file.read(reinterpret_cast<char*>(&header), sizeof(header)))
    {
        error = "tweakdb file cannot be read";
        return false;
    }

    if (header.magic != Magic || header.blobVersion != SupportedVersion || header.queriesOffset <= header.recordsOffset)
    {
        error = "tweakdb file has an unknown format";
        return false;
    }

    std::uint32_t count = 0;
    file.seekg(header.recordsOffset);
    file.read(reinterpret_cast<char*>(&count), sizeof(count));

    if (!file || static_cast<std::uint64_t>(count) * RecordSize + sizeof(count) >
                     header.queriesOffset - header.recordsOffset)
    {
        error = "tweakdb record table is damaged";
        return false;
    }

    std::vector<char> buffer(count * RecordSize);
    if (!file.read(buffer.data(), static_cast<std::streamsize>(buffer.size())))
    {
        error = "tweakdb record table is incomplete";
        return false;
    }

    m_ids.resize(count);
    for (std::size_t i = 0; i < count; ++i)
    {
        std::uint64_t value;
        std::memcpy(&value, buffer.data() + i * RecordSize, sizeof(value));
        m_ids[i] = NormalizeRecordId(value);
    }
    std::ranges::sort(m_ids);
    return true;
}

bool VanillaDatabase::Contains(RecordId id) const
{
    return std::ranges::binary_search(m_ids, id);
}
}
