#ifndef CREACT_TESTS_UNIT_RING_ENCODER_H
#define CREACT_TESTS_UNIT_RING_ENCODER_H

#include "protocol/command_ring.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace creact::test {
    constexpr size_t kShortListLimit = 256;

    class RingEncoder {
    public:
        std::vector<uint8_t> buf;

        size_t off() const { return buf.size(); }

        void raw(const void *p, size_t n) {
            const size_t at = buf.size();
            buf.resize(at + n);
            std::memcpy(buf.data() + at, p, n);
        }

        void u32(uint32_t v) { raw(&v, 4); }

        void op(creact::ring::Op code, uint32_t arg = 0) { u32(static_cast<uint32_t>(code) | (arg << 8)); }

        void padTo8() {
            if ((buf.size() & 7) != 0) u32(0);
        }

        void utf8Padded(const std::string &s) {
            raw(s.data(), s.size());
            while ((buf.size() & 3) != 0) buf.push_back(0);
        }

        void create(uint32_t handle, creact::ring::TypeId typeId) {
            op(creact::ring::Op::Create, static_cast<uint32_t>(typeId));
            u32(handle);
        }

        void destroy(uint32_t h) {
            op(creact::ring::Op::Destroy);
            u32(h);
        }

        void append(uint32_t p, uint32_t c) {
            op(creact::ring::Op::AppendChild);
            u32(p);
            u32(c);
        }

        void remove(uint32_t p, uint32_t c) {
            op(creact::ring::Op::RemoveChild);
            u32(p);
            u32(c);
        }

        void insert(uint32_t p, uint32_t c, uint32_t b) {
            op(creact::ring::Op::InsertBefore);
            u32(p);
            u32(c);
            u32(b);
        }

        void setRoot(uint32_t h) {
            op(creact::ring::Op::SetRoot);
            u32(h);
        }

        void resetTables() { op(creact::ring::Op::ResetTables); }

        void define(creact::ring::DefineKind kind, uint32_t id, const std::string &text) {
            op(creact::ring::Op::DefineKey, static_cast<uint32_t>(kind));
            u32(id);
            u32(uint32_t(text.size()));
            utf8Padded(text);
        }

        void beginProps(uint32_t handle) {
            setPropsStart_ = buf.size();
            op(creact::ring::Op::SetProps);
            u32(handle);
            entryCount_ = 0;
        }

        void endProps() {
            const uint32_t w = static_cast<uint32_t>(creact::ring::Op::SetProps) | (entryCount_ << 8);
            std::memcpy(buf.data() + setPropsStart_, &w, 4);
        }

        void entry(uint16_t keyId, creact::ring::Tag tag, uint8_t imm) {
            raw(&keyId, 2);
            buf.push_back(static_cast<uint8_t>(tag));
            buf.push_back(imm);
            entryCount_++;
        }

        void i32(uint16_t k, int32_t v) {
            entry(k, creact::ring::Tag::I32, 0);
            raw(&v, 4);
        }

        void f32(uint16_t k, float v) {
            entry(k, creact::ring::Tag::F32, 0);
            raw(&v, 4);
        }

        void f64(uint16_t k, double v) {
            entry(k, creact::ring::Tag::F64, 0);
            padTo8();
            raw(&v, 8);
        }

        void boolean(uint16_t k, bool v) { entry(k, creact::ring::Tag::Bool, v ? 1 : 0); }

        void null(uint16_t k) { entry(k, creact::ring::Tag::Null, 0); }

        void strId(uint16_t k, uint32_t id) {
            entry(k, creact::ring::Tag::StrId, 0);
            u32(id);
        }

        void utf8(uint16_t k, const std::string &s) {
            const bool shortLen = isShort(s.size());
            entry(k, creact::ring::Tag::Utf8, shortLen ? uint8_t(s.size()) : 0);
            if (!shortLen) u32(uint32_t(s.size()));

            utf8Padded(s);
        }

        void strArr(uint16_t k, const std::vector<uint32_t> &ids) {
            const bool shortN = isShort(ids.size());
            entry(k, creact::ring::Tag::StrArr, shortN ? uint8_t(ids.size()) : 0);
            if (!shortN) u32(uint32_t(ids.size()));

            for (uint32_t id: ids) u32(id);
        }

        void numArr(uint16_t k, const std::vector<double> &xs) {
            const bool shortN = isShort(xs.size());
            entry(k, creact::ring::Tag::NumArr, shortN ? uint8_t(xs.size()) : 0);
            if (!shortN) u32(uint32_t(xs.size()));

            padTo8();
            for (double x: xs) raw(&x, 8);
        }

    private:
        static bool isShort(size_t n) { return n > 0 && n < kShortListLimit; }

        size_t setPropsStart_ = 0;
        uint32_t entryCount_ = 0;
    };

    inline uint16_t keyId(const creact::ring::Decoder &d, const char *name) {
        for (uint32_t i = 1; i < 4096; ++i) {
            if (d.keyName(i) == name) return uint16_t(i);

            if (d.keyName(i).empty() && i > 1) break;
        }

        return 0;
    }

    inline uint32_t valueId(const creact::ring::Decoder &d, const char *text) {
        for (uint32_t i = 1; i < 4096; ++i) {
            if (d.valueText(i) == text) return i;

            if (d.valueText(i).empty() && i > 1) break;
        }

        return 0;
    }
}

#endif
