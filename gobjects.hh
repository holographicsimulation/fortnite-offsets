#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

// Sig: 41 B8 ? ? ? ? 4C 2B 05 ? ? ? ? 4C 8B 88 ? ? ? ? 45 31 D2 49 BB ? ? ? ? ? ? ? ? 49 BE ? ? ? ? ? ? ? ? 4B 8B 34 D1 44 8B 7E ? 45 85 FF
namespace FN::GObjects
{
    // Count
    constexpr std::uint32_t decode_count(std::uint32_t encoded)
    {
        return ((0U - encoded) + 0xA3A5E12DU);
    }

    // Chunk table
    constexpr std::uint64_t decode_chunks(std::uint64_t encoded)
    {
        return ((0ULL - encoded) + 0x7B731C97ULL);
    }

    // Object pointer
    constexpr std::uintptr_t decode_object(std::uint64_t flags, std::uint32_t encoded)
    {
        if (flags & 0x1020000000000000ULL) return 0;
        return ((flags & 0x3FFF00000000ULL) |
                static_cast<std::uint64_t>(((0U - encoded) + 0x50F372F3U))) << 3;
    }

    template<class Read>
    std::uintptr_t object_at(std::uintptr_t base, std::uint32_t index, Read&& read)
    {
        std::uint32_t raw_count{}; std::uint64_t raw_table{}, chunk{}, flags{};
        if (!read(base + 0x1C556134, &raw_count, sizeof(raw_count)) ||
            index >= decode_count(raw_count) ||
            !read(base + 0x1C556120, &raw_table, sizeof(raw_table))) return 0;
        const auto table = decode_chunks(raw_table);
        if (!table || !read(table + std::uintptr_t{index >> 16} * 8, &chunk, sizeof(chunk)) || !chunk) return 0;
        const auto item = chunk + std::uintptr_t{index & 0xFFFFU} * 24;
        std::uint32_t raw{};
        if (!read(item, &flags, sizeof(flags)) ||
            !read(item + 8, &raw, sizeof(raw))) return 0;
        return decode_object(flags, raw);
    }
}
