#ifndef CREACT_TESTS_UNIT_FONT_TEST_SUPPORT_H
#define CREACT_TESTS_UNIT_FONT_TEST_SUPPORT_H

#include "creact/assets.hpp"
#include "synthetic_font.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    class FontMemoryAssets final : public creact::IAssetSource {
    public:
        static std::string fontPath(const std::string &name) { return "fonts/" + name + ".ttf"; }

        void put(const std::string &path, std::vector<uint8_t> bytes) {
            for (auto &f: files_) {
                if (f.first == path) {
                    f.second = std::move(bytes);

                    return;
                }
            }

            files_.emplace_back(path, std::move(bytes));
        }

        void putFont(const std::string &name, std::vector<uint8_t> bytes) { put(fontPath(name), std::move(bytes)); }

        void putText(const std::string &path, const std::string &text) {
            put(path, std::vector<uint8_t>(text.begin(), text.end()));
        }

        bool read(const std::string &relPath, std::vector<uint8_t> &out) const override {
            out.clear();
            const std::vector<uint8_t> *file = find(relPath);
            if (!file) return false;

            out = *file;

            return !out.empty();
        }

        bool exists(const std::string &relPath) const override { return find(relPath) != nullptr; }

        bool list(const std::string &relDir, std::vector<std::string> &out) const override {
            const std::string prefix = relDir + "/";
            for (const auto &f: files_) {
                if (f.first.rfind(prefix, 0) == 0 && f.first.find('/', prefix.size()) == std::string::npos) {
                    out.push_back(f.first);
                }
            }

            return true;
        }

    private:
        const std::vector<uint8_t> *find(const std::string &path) const {
            for (const auto &f: files_) {
                if (f.first == path) return &f.second;
            }

            return nullptr;
        }

        std::vector<std::pair<std::string, std::vector<uint8_t>>> files_;
    };

    inline constexpr const char *kDefaultFontAsset = "fonts/Default-Regular.ttf";

    inline void putDefaultFace(FontMemoryAssets &assets, const SyntheticFace &face = {.family = "Bundled Default"}) {
        assets.put(kDefaultFontAsset, syntheticFont(face));
    }
}

#endif
