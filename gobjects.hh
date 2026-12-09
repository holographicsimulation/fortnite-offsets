#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

// Sig: 4C 8B 05 ? ? ? ? 49 B9 ? ? ? ? ? ? ? ? 4D 0F AF C1 49 B9 ? ? ? ? ? ? ? ? 4D 01 C8 C1 E9 ? 48 8D 14 52 C1 E2 ?
namespace FN::GObjects
{
    // Count
    constexpr std::uint32_t decode_count(std::uint32_t encoded)
    {
        return ((encoded * 0x6CAA3117U) + 0x6816B8B0U);
    }

    // Chunk table
    constexpr std::uint64_t decode_chunks(std::uint64_t encoded)
    {
        return ((encoded * 0xA1EAD673B74B067FULL) + 0x2F1DD090BC659965ULL);
    }

    // Object pointer
    constexpr std::uintptr_t decode_object(std::uint64_t flags, std::uint32_t encoded)
    {
        if (flags & 0x1020000000000000ULL) return 0;
        return ((flags & 0x3FFF00000000ULL) |
                static_cast<std::uint64_t>(((encoded * 0x6CAA3117U) + 0x3C26CC1FU))) << 3;
    }

    template<class Read>
    std::uintptr_t object_at(std::uintptr_t base, std::uint32_t index, Read&& read)
    {
        std::uint32_t raw_count{}; std::uint64_t raw_table{}, chunk{}, flags{};
        if (!read(base + 0x1BD5C0A4, &raw_count, sizeof(raw_count)) ||
            index >= decode_count(raw_count) ||
            !read(base + 0x1BD5C098, &raw_table, sizeof(raw_table))) return 0;
        const auto table = decode_chunks(raw_table);
        if (!table || !read(table + std::uintptr_t{index >> 16} * 8, &chunk, sizeof(chunk)) || !chunk) return 0;
        const auto item = chunk + std::uintptr_t{index & 0xFFFFU} * 24;
        std::uint32_t raw{};
        if (!read(item, &flags, sizeof(flags)) ||
            !read(item + 8, &raw, sizeof(raw))) return 0;
        return decode_object(flags, raw);
    }
}
