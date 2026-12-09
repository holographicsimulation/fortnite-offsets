#pragma once
#include <bit>
#include <cstdint>
#include <optional>
#endif

namespace FN::Decryption {
constexpr std::uint32_t byte_swap32(std::uint32_t x)
{ return ((x & 0xFFU) << 24) | ((x & 0xFF00U) << 8) | ((x & 0xFF0000U) >> 8) | (x >> 24); }
constexpr std::uint64_t byte_swap64(std::uint64_t x)
{ return (std::uint64_t{byte_swap32(static_cast<std::uint32_t>(x))} << 32) | byte_swap32(static_cast<std::uint32_t>(x >> 32)); }
using FNameReader = sdk::fname::reader;
using FieldReader = sdk::field::reader;
inline std::uintptr_t decode_ffield_pointer(std::uintptr_t raw)
{ thread_local FieldReader decoder; return decoder.decode(raw); }
constexpr std::uint32_t decode_internal_index(std::uint32_t encoded) {
    const auto value = ((encoded * 0x6CAA3117U) + 0xFC699F0FU);
    return value;
}
constexpr std::uint32_t decode_property_offset(std::uint32_t encoded)
{ return encoded; }
inline std::uint32_t decrypt_fname_index(std::uint32_t raw)
{
    if (raw == 0x0U) return 0x0U;
    if (raw == 0x2427223U) return 0x84F10BDBU;
    return 0x84F10BDBU + 0x6CAA3117U * raw;
}

inline std::uint32_t decrypt_fname_number(std::uint32_t raw)
{
    if (raw == 0x0U) return 0xFFFFFFFFU;
    if (raw == 0xF2DD4928U) return 0x5E8DC567U;
    return 0x5E8DC567U + 0x6CAA3117U * raw;
}

inline std::uint16_t decrypt_fname_len(std::uint16_t header)
{ return static_cast<std::uint16_t>(((header >> 1) & 0x3FFU) ^ 0x2ADU); }
inline bool is_fname_wide(std::uint16_t header) { return (header & 0x1U) != 0; }
inline constexpr std::uintptr_t fname_number_offset = 0x2;
inline constexpr std::uintptr_t fname_redirect_offset = 0x6;
inline constexpr std::uintptr_t fname_text_offset = 0x2;
template<class Read> std::uintptr_t get_fname_entry(std::uint32_t raw, std::uintptr_t base, Read&& read)
{
    const auto index = decrypt_fname_index(raw);
    std::uintptr_t chunk{};
    if (!read(base + 0x1BC7E5C0 + 0x6768 + std::uintptr_t{index >> 16} * sizeof(std::uintptr_t), &chunk, sizeof(chunk)) || !chunk) return 0;
    return chunk + std::uintptr_t{index & 0xFFFFU} * 2;
}

inline void transform_fname_bytes(const std::uint8_t* src, std::uint8_t* dst, std::uint32_t count, std::uint32_t len)
{
    const std::uint32_t mixed = 0x1F6DU * len + 0x37C4A2U;
    std::uint32_t state = (len ^ std::rotl(len, 26)) + (mixed ^ (mixed >> 10));
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint32_t next = 0x1F6DU * state + 0x37C4A2U;
        state = (state ^ std::rotl(state, 26)) + (next ^ (next >> 10));
        dst[i] = static_cast<std::uint8_t>(0x15U * (src[i] - state));
    }
    for (std::uint32_t i = 0; i < count / 2; ++i) { const auto saved = dst[i]; dst[i] = dst[count - 1 - i]; dst[count - 1 - i] = saved; }
}

inline void decrypt_fname_bytes(const std::uint8_t* src, std::uint8_t* dst, std::uint32_t count, std::uint32_t len)
{ if (!dst || (!src && count)) return; transform_fname_bytes(src,dst,count,len); dst[count]=0; }
inline bool decrypt_fname_bytes(std::uint8_t* bytes, std::size_t count, std::uint32_t len)
{ if (!bytes || count > UINT32_MAX) return false; transform_fname_bytes(bytes,bytes,static_cast<std::uint32_t>(count),len); return true; }
inline std::uint32_t fname(std::uint32_t raw) { return decrypt_fname_index(raw); }
inline std::int32_t fname_suffix(std::uint32_t raw) { return std::bit_cast<std::int32_t>(decrypt_fname_number(raw)); }

template<class Read> std::optional<std::string> resolve_fname(std::uint32_t raw, std::uintptr_t base, Read&& read)
{
    auto entry = get_fname_entry(raw,base,read);
    std::uint16_t header{};
    if (!entry || !read(entry,&header,sizeof(header))) return {};
    bool numbered{}; std::uint32_t number{};
    if (!decrypt_fname_len(header)) {
        std::uint32_t encoded_number{}, redirect{};
        if (!read(entry+fname_number_offset,&encoded_number,sizeof(encoded_number)) ||
            !read(entry+fname_redirect_offset,&redirect,sizeof(redirect))) return {};
        number=decrypt_fname_number(encoded_number); numbered=true;
        entry=get_fname_entry(redirect,base,read);
        if (!entry || !read(entry,&header,sizeof(header))) return {};
    }
    const auto length=decrypt_fname_len(header);
    if (!length || length>4096) return {};
    const auto wide=is_fname_wide(header);
    const auto count=static_cast<std::uint32_t>(length)*(wide?2U:1U);
    std::vector<std::uint8_t> source(count),decoded(count+1);
    if (!read(entry+fname_text_offset,source.data(),source.size())) return {};
    decrypt_fname_bytes(source.data(),decoded.data(),count,length);
    std::u16string text(length,0);
    if (wide) std::memcpy(text.data(),decoded.data(),count);
    else for (std::size_t i=0;i<length;++i)
        text[i]=static_cast<char16_t>(static_cast<std::int16_t>(static_cast<std::int8_t>(decoded[i])));
    if (text.find(u'\0')!=std::u16string::npos) return {};
    auto result=analysis::utf16_text(text);
    if (!result || result->empty()) return {};
    if (numbered) *result+='_'+std::to_string(number);
    return result;
}
}
