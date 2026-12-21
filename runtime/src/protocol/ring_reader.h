#ifndef CREACT_PROTOCOL_RING_READER_H
#define CREACT_PROTOCOL_RING_READER_H

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace creact::ring {
    class Reader {
    public:
        Reader(const uint8_t *data, size_t len) : data_(data), len_(len) {}

        bool atEnd() const { return off_ >= len_; }

        bool aligned4() const { return (off_ & 3u) == 0; }

        size_t offset() const { return off_; }

        const char *error() const { return error_; }

        bool fail(const char *why) {
            if (!error_) error_ = why;

            return false;
        }

        bool has(uint64_t count, size_t elementBytes = 1) {
            if (off_ <= len_ && count <= (len_ - off_) / elementBytes) return true;

            return fail("truncated command");
        }

        void alignTo8() { off_ = (off_ + 7u) & ~size_t(7); }

        void skip(size_t bytes) { off_ += bytes; }

        bool u32(uint32_t *out) { return scalar(out); }

        bool i32(int32_t *out) { return scalar(out); }

        bool f32(float *out) { return scalar(out); }

        bool f64(double *out) {
            alignTo8();

            return scalar(out);
        }

        bool u32s(uint32_t *out, size_t count) {
            for (size_t i = 0; i < count; ++i) {
                if (!u32(&out[i])) return false;
            }

            return true;
        }

        bool paddedBytes(uint32_t byteLen, std::string_view *out) {
            const uint64_t padded = (uint64_t(byteLen) + 3u) & ~uint64_t(3);
            if (!has(padded)) return false;

            *out = std::string_view(reinterpret_cast<const char *>(data_ + off_), byteLen);
            off_ += size_t(padded);

            return true;
        }

        uint32_t peekU32(size_t index) const { return peek<uint32_t>(index); }

        double peekF64(size_t index) const { return peek<double>(index); }

    private:
        template<class T>
        bool scalar(T *out) {
            if (!has(1, sizeof(T))) return false;

            std::memcpy(out, data_ + off_, sizeof(T));
            off_ += sizeof(T);

            return true;
        }

        template<class T>
        T peek(size_t index) const {
            T v;
            std::memcpy(&v, data_ + off_ + index * sizeof(T), sizeof(T));

            return v;
        }

        const uint8_t *data_;
        size_t len_;
        size_t off_ = 0;
        const char *error_ = nullptr;
    };
}

#endif
