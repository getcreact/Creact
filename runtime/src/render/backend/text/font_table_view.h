#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_TABLE_VIEW_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_TABLE_VIEW_H

#include <cstddef>
#include <cstdint>
#include <span>

namespace creact {
    struct FontTableView {
        std::span<const uint8_t> bytes;

        bool has(size_t offset, size_t length) const {
            return offset <= bytes.size() && length <= bytes.size() - offset;
        }

        FontTableView from(size_t offset) const {
            return offset <= bytes.size() ? FontTableView{bytes.subspan(offset)} : FontTableView{};
        }

        std::span<const uint8_t> slice(size_t offset, size_t length) const {
            return has(offset, length) ? bytes.subspan(offset, length) : std::span<const uint8_t>();
        }

        uint8_t u8(size_t offset) const { return has(offset, 1) ? bytes[offset] : 0; }

        int8_t i8(size_t offset) const { return static_cast<int8_t>(u8(offset)); }

        uint16_t u16(size_t offset) const {
            return has(offset, 2) ? uint16_t((bytes[offset] << 8) | bytes[offset + 1]) : 0;
        }

        int16_t i16(size_t offset) const { return static_cast<int16_t>(u16(offset)); }

        uint32_t u24(size_t offset) const {
            return has(offset, 3)
                       ? (uint32_t(bytes[offset]) << 16) | (uint32_t(bytes[offset + 1]) << 8) | bytes[offset + 2]
                       : 0;
        }

        uint32_t u32(size_t offset) const {
            return has(offset, 4) ? (uint32_t(u16(offset)) << 16) | u16(offset + 2) : 0;
        }
    };
}

#endif
