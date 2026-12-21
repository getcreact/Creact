#ifndef CREACT_RENDER_GENERATED_IMAGES_H
#define CREACT_RENDER_GENERATED_IMAGES_H

#include "render/image_decode.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    bool isGeneratedImage(std::string_view asset);

    std::string newGeneratedImageName(std::string_view kind);

    void publishGeneratedImage(const std::string &asset, uint32_t width, uint32_t height, std::vector<uint32_t> rgba);

    void releaseGeneratedImage(const std::string &asset);

    DecodedImage copyGeneratedImage(const std::string &asset);

    ImageSize generatedImageSize(const std::string &asset);

    size_t generatedImageCount();
}

#endif
