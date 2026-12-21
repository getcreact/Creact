#ifndef CREACT_CORE_UTF8_PATH_H
#define CREACT_CORE_UTF8_PATH_H

#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

namespace creact {
    std::filesystem::path pathFromUtf8(std::string_view utf8);

    std::string utf8FromPath(const std::filesystem::path &path);

    struct FileCloser {
        void operator()(std::FILE *f) const { std::fclose(f); }
    };

    using UniqueFile = std::unique_ptr<std::FILE, FileCloser>;

    UniqueFile openUtf8File(const std::string &utf8Path, const char *mode);
}

#endif
