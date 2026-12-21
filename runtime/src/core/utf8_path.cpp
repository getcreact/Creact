#include "core/utf8_path.h"

#include <cstring>

namespace creact {
    std::filesystem::path pathFromUtf8(std::string_view utf8) {
        return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
    }

    std::string utf8FromPath(const std::filesystem::path &path) {
        const std::u8string utf8 = path.generic_u8string();

        return std::string(utf8.begin(), utf8.end());
    }

    UniqueFile openUtf8File(const std::string &utf8Path, const char *mode) {
#if defined(_WIN32)
        const std::wstring wideMode(mode, mode + std::strlen(mode));

        return UniqueFile(_wfopen(pathFromUtf8(utf8Path).c_str(), wideMode.c_str()));
#else
        return UniqueFile(std::fopen(utf8Path.c_str(), mode));
#endif
    }
}
