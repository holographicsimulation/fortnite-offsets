#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

// Sig: 48 B8 ? ? ? ? ? ? ? ? 48 0F AF 05 ? ? ? ? 48 B9 ? ? ? ? ? ? ? ? 48 01 C1
namespace FN::WorldGlobal
{
    // World pointer
    constexpr std::uint64_t decode(std::uint64_t encoded)
    {
        return ((encoded * 0xA1EAD673B74B067FULL) + 0xA336886803746E49ULL);
    }

    template<class Read>
    std::uintptr_t get(std::uintptr_t base, Read&& read)
    {
        std::uint64_t encoded{};
        return read(base + 0x1BDD0240, &encoded, sizeof(encoded)) ? decode(encoded) : 0;
    }
}
