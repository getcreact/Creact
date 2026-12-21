#ifndef CREACT_CORE_ASCII_H
#define CREACT_CORE_ASCII_H

#include <cstddef>
#include <string>
#include <string_view>

namespace creact {
    inline bool isAsciiDigit(char c) {
        return c >= '0' && c <= '9';
    }

    inline bool isAsciiUpper(char c) {
        return c >= 'A' && c <= 'Z';
    }

    inline bool isAsciiLower(char c) {
        return c >= 'a' && c <= 'z';
    }

    inline bool isAsciiAlpha(char c) {
        return isAsciiLower(c) || isAsciiUpper(c);
    }

    inline bool isBlank(char c) {
        return c == ' ' || c == '\t';
    }

    inline bool isAsciiSpace(char c) {
        return isBlank(c) || c == '\n' || c == '\r';
    }

    inline std::string_view trimAscii(std::string_view s) {
        while (!s.empty() && isAsciiSpace(s.front())) s.remove_prefix(1);
        while (!s.empty() && isAsciiSpace(s.back())) s.remove_suffix(1);

        return s;
    }

    inline char asciiLower(char c) {
        return isAsciiUpper(c) ? char(c - 'A' + 'a') : c;
    }

    inline char asciiUpper(char c) {
        return isAsciiLower(c) ? char(c - 'a' + 'A') : c;
    }

    inline std::string asciiLowered(std::string s) {
        for (auto &c: s) c = asciiLower(c);

        return s;
    }

    inline bool asciiIEquals(std::string_view a, std::string_view b) {
        if (a.size() != b.size()) return false;

        for (size_t i = 0; i < a.size(); ++i) {
            if (asciiLower(a[i]) != asciiLower(b[i])) return false;
        }

        return true;
    }

    inline int hexDigitValue(char c) {
        if (c >= '0' && c <= '9') return c - '0';

        if (c >= 'a' && c <= 'f') return 10 + (c - 'a');

        if (c >= 'A' && c <= 'F') return 10 + (c - 'A');

        return -1;
    }
}

#endif
