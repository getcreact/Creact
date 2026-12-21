#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_DATA_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_DATA_H

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace creact {
    class FontData {
        struct MappedFile {
            explicit MappedFile() = default;
        };

    public:
        explicit FontData(std::vector<uint8_t> bytes) : owned_(std::move(bytes)), view_(owned_) {}

        FontData(MappedFile, std::span<const uint8_t> view) : view_(view), mapped_(true) {}

        ~FontData();

        FontData(const FontData &) = delete;

        FontData &operator=(const FontData &) = delete;

        static std::shared_ptr<const FontData> fromFile(const std::string &utf8Path);

        std::span<const uint8_t> bytes() const { return view_; }

        bool mapped() const { return mapped_; }

    private:
        std::vector<uint8_t> owned_;
        std::span<const uint8_t> view_;
        bool mapped_ = false;
    };
}

#endif
