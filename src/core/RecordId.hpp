#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace ModOrigins
{
/// Same value the game uses for a TweakDBID: CRC32 of the name plus its length.
using RecordId = std::uint64_t;

namespace Detail
{
constexpr std::array<std::uint32_t, 256> MakeCrcTable()
{
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t i = 0; i < 256; ++i)
    {
        std::uint32_t c = i;
        for (int k = 0; k < 8; ++k)
        {
            c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        }
        table[i] = c;
    }
    return table;
}

inline constexpr auto CrcTable = MakeCrcTable();
}

constexpr RecordId ComposeRecordId(std::uint32_t hash, std::uint8_t length)
{
    return static_cast<RecordId>(hash) | (static_cast<RecordId>(length) << 32);
}

constexpr RecordId MakeRecordId(std::string_view name)
{
    std::uint32_t c = 0xFFFFFFFFu;
    for (const char ch : name)
    {
        c = Detail::CrcTable[(c ^ static_cast<std::uint8_t>(ch)) & 0xFF] ^ (c >> 8);
    }
    return ComposeRecordId(c ^ 0xFFFFFFFFu, static_cast<std::uint8_t>(name.size()));
}

/// Drops the runtime-only offset bytes the game stores in the upper part of a TweakDBID.
constexpr RecordId NormalizeRecordId(std::uint64_t value)
{
    return value & 0xFFFFFFFFFFull;
}

static_assert(MakeRecordId("123456789") == ComposeRecordId(0xCBF43926u, 9));
}
