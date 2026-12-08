#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

// Sig: BA ? ? ? ? 48 2B 15 ? ? ? ? 45 31 C0 4E 8B 0C C1
namespace FN::WorldGlobal
{
    // World pointer
    constexpr std::uint64_t decode(std::uint64_t encoded)
    {
        return ((0ULL - encoded) + 0xB52B23A9ULL);
    }

    template<class Read>
    std::uintptr_t get(std::uintptr_t base, Read&& read)
    {
        std::uint64_t encoded{};
        return read(base + 0x1C5CA2F0, &encoded, sizeof(encoded)) ? decode(encoded) : 0;
    }
}
