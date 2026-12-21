#include "engine/bytecode_cache.h"

#include "core/utf8_path.h"

#include <quickjs.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <system_error>

namespace creact::bytecode {
    namespace {
        constexpr uint32_t kMagic = 0x43524243u;
        constexpr uint32_t kFormatVersion = 3u;
        constexpr uint8_t kEndianLittle = 1u;
        constexpr uint8_t kEndianBig = 2u;
        constexpr uint64_t kMaxPayloadBytes = 1ull << 31;

        uint8_t hostEndianness() {
            const uint16_t probe = 0x0102u;
            uint8_t bytes[2];
            std::memcpy(bytes, &probe, sizeof(probe));

            return bytes[0] == 0x02u ? kEndianLittle : kEndianBig;
        }

        uint64_t contentHash(const void *data, size_t len) {
            const auto *p = static_cast<const uint8_t *>(data);
            uint64_t h = 1469598103934665603ull ^ uint64_t(len);
            size_t i = 0;
            for (; i + 8 <= len; i += 8) {
                uint64_t word;
                std::memcpy(&word, p + i, sizeof(word));
                h = (h ^ word) * 1099511628211ull;
                h ^= h >> 29;
            }
            for (; i < len; ++i) h = (h ^ p[i]) * 1099511628211ull;
            h ^= h >> 32;
            h *= 0xff51afd7ed558ccdull;
            h ^= h >> 29;

            return h;
        }

        bool matchesEngine(const CacheHeader &got) {
            const CacheHeader self = headerFor(std::string_view());

            return got.magic == self.magic && got.formatVersion == self.formatVersion &&
                   got.qjsMajor == self.qjsMajor && got.qjsMinor == self.qjsMinor && got.qjsPatch == self.qjsPatch &&
                   got.pointerSize == self.pointerSize && got.endianness == self.endianness;
        }

        bool matchesSource(const CacheHeader &want, const CacheHeader &got) {
            return want.sourceLength == got.sourceLength && want.sourceHash == got.sourceHash;
        }

        bool usableHeader(const CacheHeader &got, const CacheHeader *expected) {
            return matchesEngine(got) && (!expected || matchesSource(*expected, got)) && got.payloadLength > 0 &&
                   got.payloadLength < kMaxPayloadBytes;
        }

        std::optional<std::vector<uint8_t>> readPayload(std::FILE *in, const CacheHeader &header) {
            std::vector<uint8_t> payload(size_t(header.payloadLength));
            if (std::fread(payload.data(), 1, payload.size(), in) != payload.size()) return std::nullopt;

            if (contentHash(payload.data(), payload.size()) != header.payloadHash) return std::nullopt;

            return payload;
        }

        std::optional<std::vector<uint8_t>> readUsableImage(std::FILE *in, const CacheHeader *expected) {
            CacheHeader got{};
            if (std::fread(&got, 1, sizeof(got), in) != sizeof(got) || !usableHeader(got, expected))
                return std::nullopt;

            return readPayload(in, got);
        }
    }

    CacheHeader headerFor(std::string_view source) {
        CacheHeader h{};
        h.magic = kMagic;
        h.formatVersion = kFormatVersion;
        h.qjsMajor = QJS_VERSION_MAJOR;
        h.qjsMinor = QJS_VERSION_MINOR;
        h.qjsPatch = QJS_VERSION_PATCH;
        h.pointerSize = uint32_t(sizeof(void *));
        h.endianness = hostEndianness();
        h.sourceLength = uint64_t(source.size());
        h.sourceHash = contentHash(source.data(), source.size());

        return h;
    }

    std::optional<std::vector<uint8_t>> readImage(const std::string &path, const CacheHeader *expected) {
        const UniqueFile in = openUtf8File(path, "rb");
        if (!in) return std::nullopt;

        return readUsableImage(in.get(), expected);
    }

    bool writeImage(const std::string &path, const CacheHeader &header, std::span<const uint8_t> payload) {
        CacheHeader stamped = header;
        stamped.payloadLength = uint64_t(payload.size());
        stamped.payloadHash = contentHash(payload.data(), payload.size());

        const std::string tmpPath = path + ".tmp";
        UniqueFile out = openUtf8File(tmpPath, "wb");
        if (!out) return false;

        const bool wrote = std::fwrite(&stamped, 1, sizeof(stamped), out.get()) == sizeof(stamped) &&
                           std::fwrite(payload.data(), 1, payload.size(), out.get()) == payload.size();
        const bool closed = std::fclose(out.release()) == 0;
        std::error_code ec;
        if (!wrote || !closed) {
            std::filesystem::remove(pathFromUtf8(tmpPath), ec);

            return false;
        }

        std::filesystem::remove(pathFromUtf8(path), ec);
        std::filesystem::rename(pathFromUtf8(tmpPath), pathFromUtf8(path), ec);
        if (ec) {
            std::filesystem::remove(pathFromUtf8(tmpPath), ec);

            return false;
        }

        return true;
    }
}
