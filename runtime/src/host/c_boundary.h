#ifndef CREACT_HOST_C_BOUNDARY_H
#define CREACT_HOST_C_BOUNDARY_H

#include "creact/creact.h"
#include "diagnostics/log.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <utility>

namespace creact {
    inline std::string orEmpty(const char *s) {
        return s ? std::string(s) : std::string();
    }

    inline void logDroppedException(const char *where) noexcept {
        try {
            CREACT_LOG_ERROR("%s threw, and the exception was dropped at the C boundary", where);
        } catch (...) {
        }
    }

    template<typename Fn>
    void dropExceptions(const char *where, Fn &&fn) noexcept {
        try {
            std::forward<Fn>(fn)();
        } catch (...) {
            logDroppedException(where);
        }
    }

    inline constexpr size_t kMaxStructGrowth = 4096;

    constexpr size_t firstReleasedSize(const creact_bridge_router &) {
        return offsetof(creact_bridge_router, query) + sizeof(creact_query_fn);
    }

    constexpr size_t firstReleasedSize(const creact_asset_source &) {
        return offsetof(creact_asset_source, free_buffer) + sizeof(creact_asset_free_fn);
    }

    constexpr size_t firstReleasedSize(const creact_text_input_hints &) {
        return offsetof(creact_text_input_hints, secure) + sizeof(bool);
    }

    constexpr size_t firstReleasedSize(const creact_http_response &) {
        return offsetof(creact_http_response, error) + sizeof(const char *);
    }

    constexpr size_t firstReleasedSize(const creact_websocket_sink &) {
        return offsetof(creact_websocket_sink, close) + sizeof(creact_websocket_sink::close);
    }

    constexpr size_t firstReleasedSize(const creact_platform_conventions &) {
        return offsetof(creact_platform_conventions, font_emoji_file) + sizeof(const char *);
    }

    constexpr size_t firstReleasedSize(const creact_host_create_info &) {
        return offsetof(creact_host_create_info, window_hidden) + sizeof(bool);
    }

    template<typename T>
    bool setsUnknownFields(const T *in, uint32_t size) {
        if (size <= sizeof(T)) return false;

        const auto *bytes = reinterpret_cast<const unsigned char *>(in);

        return std::any_of(bytes + sizeof(T), bytes + size, [](unsigned char b) { return b != 0; });
    }

    template<typename T>
    std::optional<std::string> versionedStructProblem(const T *in, const char *name) {
        const uint32_t size = in->struct_size;
        const size_t oldest = firstReleasedSize(*in);
        if (size < oldest) {
            return std::string(name) + ".struct_size is " + std::to_string(size) + ", smaller than the oldest " + name +
                   " layout (" + std::to_string(oldest) + " bytes)";
        }

        if (size > sizeof(T) + kMaxStructGrowth) {
            return std::string(name) + ".struct_size is " + std::to_string(size) + ", which looks uninitialised";
        }

        if (setsUnknownFields(in, size)) {
            return std::string(name) +
                   " sets fields this creact does not know because it was built against newer headers";
        }

        return std::nullopt;
    }

    template<typename T>
    std::optional<T> copyVersionedStruct(const T *in, const char *name, std::string *error) {
        std::optional<std::string> problem = versionedStructProblem(in, name);
        if (problem) {
            if (error) *error = std::move(*problem);

            return std::nullopt;
        }

        T out{};
        std::memcpy(&out, in, std::min<size_t>(in->struct_size, sizeof(T)));

        return out;
    }

    template<typename T>
    bool writeVersionedStruct(T full, T *out) {
        if (!out || out->struct_size < firstReleasedSize(*out)) return false;

        full.struct_size = out->struct_size;
        std::memcpy(out, &full, std::min<size_t>(out->struct_size, sizeof(T)));

        return true;
    }
}

#endif
