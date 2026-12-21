#ifndef CREACT_ASSETS_HPP
#define CREACT_ASSETS_HPP

#include "creact/export.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace creact {
    class CREACT_API IAssetSource {
    public:
        virtual ~IAssetSource() = default;

        virtual bool read(const std::string &relPath, std::vector<uint8_t> &out) const = 0;

        virtual bool exists(const std::string &relPath) const = 0;

        virtual bool list([[maybe_unused]] const std::string &relDir,
                          [[maybe_unused]] std::vector<std::string> &out) const {
            return false;
        }
    };
}

#if defined(__ANDROID__)

struct AAssetManager;

namespace creact {
    CREACT_API std::unique_ptr<IAssetSource> makeAndroidAssetSource(AAssetManager *manager);
}

#endif

#endif
