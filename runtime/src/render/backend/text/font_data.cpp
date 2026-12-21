#include "render/backend/text/font_data.h"

#include "assets/asset_sources.h"
#include "core/utf8_path.h"

#include <optional>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#define CREACT_FONT_DATA_WIN32 1
#elif !defined(__SWITCH__) && defined(__has_include)
#if __has_include(<sys/mman.h>)
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#define CREACT_FONT_DATA_MMAP 1
#endif
#endif

namespace creact {
    namespace {
#if defined(CREACT_FONT_DATA_WIN32)
        std::optional<size_t> fileSize(HANDLE file) {
            LARGE_INTEGER size{};
            if (!GetFileSizeEx(file, &size) || size.QuadPart <= 0) return std::nullopt;

            if (static_cast<unsigned long long>(size.QuadPart) > SIZE_MAX) return std::nullopt;

            return static_cast<size_t>(size.QuadPart);
        }

        std::optional<std::span<const uint8_t>> mapReadOnly(const std::string &utf8Path) {
            HANDLE file = CreateFileW(pathFromUtf8(utf8Path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                      nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file == INVALID_HANDLE_VALUE) return std::nullopt;

            const std::optional<size_t> size = fileSize(file);
            HANDLE mapping = size ? CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr) : nullptr;
            CloseHandle(file);
            if (!mapping) return std::nullopt;

            const void *view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
            CloseHandle(mapping);
            if (!view) return std::nullopt;

            return std::span(static_cast<const uint8_t *>(view), *size);
        }

        void unmap(std::span<const uint8_t> view) {
            UnmapViewOfFile(view.data());
        }
#elif defined(CREACT_FONT_DATA_MMAP)
        std::optional<std::span<const uint8_t>> mapReadOnly(const std::string &utf8Path) {
            const int fd = ::open(utf8Path.c_str(), O_RDONLY);
            if (fd < 0) return std::nullopt;

            struct stat info{};
            const bool sized = ::fstat(fd, &info) == 0 && info.st_size > 0;
            void *view = sized ? ::mmap(nullptr, static_cast<size_t>(info.st_size), PROT_READ, MAP_PRIVATE, fd, 0)
                               : MAP_FAILED;
            ::close(fd);
            if (view == MAP_FAILED) return std::nullopt;

            return std::span(static_cast<const uint8_t *>(view), static_cast<size_t>(info.st_size));
        }

        void unmap(std::span<const uint8_t> view) {
            ::munmap(const_cast<uint8_t *>(view.data()), view.size());
        }
#else
        std::optional<std::span<const uint8_t>> mapReadOnly(const std::string &) {
            return std::nullopt;
        }

        void unmap(std::span<const uint8_t>) {
        }
#endif
    }

    FontData::~FontData() {
        if (mapped_) unmap(view_);
    }

    std::shared_ptr<const FontData> FontData::fromFile(const std::string &utf8Path) {
        if (const auto view = mapReadOnly(utf8Path)) return std::make_shared<const FontData>(MappedFile{}, *view);

        std::vector<uint8_t> bytes;
        if (!FilesystemAssetSource().read(utf8Path, bytes) || bytes.empty()) return nullptr;

        return std::make_shared<const FontData>(std::move(bytes));
    }
}
