#include "render/generated_images.h"

#include <atomic>
#include <mutex>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace creact {
    namespace {
        constexpr std::string_view kGeneratedPrefix = "creact:";

        struct GeneratedImage {
            uint32_t width = 0;
            uint32_t height = 0;
            std::vector<uint32_t> rgba;
        };

        struct GeneratedImages {
            std::mutex mu;
            std::unordered_map<std::string, GeneratedImage> images;
            std::atomic<uint64_t> nextId{1};
        };

        GeneratedImages &store() {
            static GeneratedImages images;

            return images;
        }
    }

    bool isGeneratedImage(std::string_view asset) {
        return asset.starts_with(kGeneratedPrefix);
    }

    std::string newGeneratedImageName(std::string_view kind) {
        const uint64_t id = store().nextId.fetch_add(1, std::memory_order_relaxed);

        return std::string(kGeneratedPrefix).append(kind).append("/").append(std::to_string(id));
    }

    void publishGeneratedImage(const std::string &asset, uint32_t width, uint32_t height, std::vector<uint32_t> rgba) {
        GeneratedImages &s = store();
        std::lock_guard<std::mutex> lock(s.mu);
        s.images[asset] = GeneratedImage{width, height, std::move(rgba)};
    }

    void releaseGeneratedImage(const std::string &asset) {
        GeneratedImages &s = store();
        std::lock_guard<std::mutex> lock(s.mu);
        s.images.erase(asset);
    }

    DecodedImage copyGeneratedImage(const std::string &asset) {
        GeneratedImages &s = store();
        std::lock_guard<std::mutex> lock(s.mu);
        const auto it = s.images.find(asset);
        if (it == s.images.end()) return {};

        return copyPixels(it->second.width, it->second.height, it->second.rgba);
    }

    ImageSize generatedImageSize(const std::string &asset) {
        GeneratedImages &s = store();
        std::lock_guard<std::mutex> lock(s.mu);
        const auto it = s.images.find(asset);
        if (it == s.images.end() || it->second.rgba.empty()) return {};

        return {it->second.width, it->second.height};
    }

    size_t generatedImageCount() {
        GeneratedImages &s = store();
        std::lock_guard<std::mutex> lock(s.mu);

        return s.images.size();
    }
}
