#ifndef CREACT_ENGINE_BYTECODE_CACHE_H
#define CREACT_ENGINE_BYTECODE_CACHE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace creact::bytecode {
    struct CacheHeader {
        uint32_t magic;
        uint32_t formatVersion;
        uint32_t qjsMajor;
        uint32_t qjsMinor;
        uint32_t qjsPatch;
        uint32_t pointerSize;
        uint8_t endianness;
        uint8_t pad[7];
        uint64_t sourceLength;
        uint64_t sourceHash;
        uint64_t payloadLength;
        uint64_t payloadHash;
    };

    CacheHeader headerFor(std::string_view source);

    std::optional<std::vector<uint8_t>> readImage(const std::string &path, const CacheHeader *expected);

    bool writeImage(const std::string &path, const CacheHeader &header, std::span<const uint8_t> payload);
}

#endif
