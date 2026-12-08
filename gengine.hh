#pragma once
#include <cstdint>
#include <cstddef>

namespace FN::EngineGlobal {
inline constexpr bool resolved = true;
//  Engine -> GameViewportClient -> World pointer chain.
// the pointer loads (after each checked external read):
//   mov rax, [module + 0x1C5CBD78]
//   mov rax, [rax + 0xB70]
//   mov rcx, [rax + 0x78]
//   cmp rcx, [rax + 0x78]
template<class Read> std::uintptr_t get_uworld(std::uintptr_t base, Read&& read)
{
    if (!resolved || !base) return 0;
    const auto pointer = [](std::uintptr_t p) { return p >= 0x10000 && p <= 0x7FFFFFFEFFFFULL && !(p & 7); };
    std::uintptr_t engine{}, viewport{}, first{}, second{};
    if (base > UINTPTR_MAX - 0x1C5CBD78 ||
        !read(base + 0x1C5CBD78, &engine, sizeof(engine)) || !pointer(engine)) return 0;
    if (!read(engine + 0xB70, &viewport, sizeof(viewport)) || !pointer(viewport)) return 0;
    if (!read(viewport + 0x78, &first, sizeof(first)) || !pointer(first) ||
        !read(viewport + 0x78, &second, sizeof(second)) || first != second) return 0;
    return first;
}
}
