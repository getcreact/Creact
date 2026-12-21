#include "engine/bindings/os_random.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#include <limits>
#elif defined(__APPLE__) || defined(__ANDROID__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
#include <stdlib.h>
#elif defined(__linux__)
#include <cerrno>
#include <sys/random.h>
#elif defined(__SWITCH__)
#include <switch/kernel/random.h>
#endif

namespace creact {
#if defined(_WIN32)
    bool fillFromOsRandom(std::span<uint8_t> out) {
        if (out.size() > std::numeric_limits<ULONG>::max()) return false;

        const auto length = ULONG(out.size());

        return BCRYPT_SUCCESS(BCryptGenRandom(nullptr, out.data(), length, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    }
#elif defined(__APPLE__) || defined(__ANDROID__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
    bool fillFromOsRandom(std::span<uint8_t> out) {
        arc4random_buf(out.data(), out.size());

        return true;
    }
#elif defined(__linux__)
    bool fillFromOsRandom(std::span<uint8_t> out) {
        for (size_t filled = 0; filled < out.size();) {
            const ssize_t n = getrandom(out.data() + filled, out.size() - filled, 0);
            if (n > 0) filled += size_t(n);
            else if (n < 0 && errno != EINTR) return false;
        }

        return true;
    }
#elif defined(__SWITCH__)
    bool fillFromOsRandom(std::span<uint8_t> out) {
        randomGet(out.data(), out.size());

        return true;
    }
#else
    bool fillFromOsRandom(std::span<uint8_t>) {
        return false;
    }
#endif
}
