#ifndef CREACT_RENDER_GIF_GIF_LZW_H
#define CREACT_RENDER_GIF_GIF_LZW_H

#include <cstddef>
#include <cstdint>
#include <span>

namespace creact {
    size_t decodeGifLzw(std::span<const uint8_t> codes, uint32_t minCodeSize, std::span<uint8_t> out);
}

#endif
