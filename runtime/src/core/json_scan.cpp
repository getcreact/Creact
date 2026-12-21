#include "core/json_scan.h"

#include "core/ascii.h"
#include "core/strtod.h"
#include "core/utf8.h"

#include <cmath>
#include <cstring>

namespace creact {
    namespace {
        bool isHighSurrogate(uint32_t cp) {
            return cp >= 0xD800 && cp <= 0xDBFF;
        }

        bool isLowSurrogate(uint32_t cp) {
            return cp >= 0xDC00 && cp <= 0xDFFF;
        }

        uint32_t combineSurrogates(uint32_t high, uint32_t low) {
            return 0x10000 + ((high - 0xD800) << 10) + (low - 0xDC00);
        }

        char simpleEscape(char esc) {
            switch (esc) {
                case '"': return '"';
                case '\\': return '\\';
                case '/': return '/';
                case 'n': return '\n';
                case 't': return '\t';
                case 'r': return '\r';
                case 'b': return '\b';
                case 'f': return '\f';
                default: return 0;
            }
        }
    }

    void JsonScanner::skipWS() {
        while (!eof() && isAsciiSpace(*p)) ++p;
    }

    bool JsonScanner::expect(char c) {
        skipWS();
        if (eof() || *p != c) return fail(std::string("expected '") + c + "'");

        ++p;

        return true;
    }

    bool JsonScanner::peek(char c) {
        skipWS();

        return !eof() && *p == c;
    }

    bool JsonScanner::matchLiteral(const char *lit) {
        const auto n = ptrdiff_t(std::strlen(lit));
        if (end - p < n) return false;

        if (std::strncmp(p, lit, size_t(n)) != 0) return false;

        p += n;

        return true;
    }

    bool JsonScanner::atNumber() const {
        return !eof() && (*p == '-' || *p == '.' || isAsciiDigit(*p));
    }

    bool JsonScanner::parseNumber(double *out) {
        skipWS();
        if (eof()) return fail("unexpected eof");

        const char *start = p;
        const char *q = numberSpanEnd(p, end, false);
        if (q == start) return fail("bad number at byte " + std::to_string(offset()));

        const std::string text(start, size_t(q - start));
        char *endp = nullptr;
        const double d = parseDecimal(text.c_str(), &endp);
        if (endp == text.c_str()) return fail("bad number at byte " + std::to_string(offset()));

        if (!std::isfinite(d)) return fail("number out of range at byte " + std::to_string(offset()));

        p = q;
        *out = d;

        return true;
    }

    bool JsonScanner::readHex4(uint32_t *out) {
        if (end - p < 4) return false;

        uint32_t v = 0;
        for (int i = 0; i < 4; ++i) {
            const int d = hexDigitValue(p[i]);
            if (d < 0) return false;

            v = (v << 4) | uint32_t(d);
        }
        p += 4;
        *out = v;

        return true;
    }

    bool JsonScanner::readLowSurrogate(uint32_t *out) {
        if (end - p < 2 || p[0] != '\\' || p[1] != 'u') return false;

        const char *save = p;
        p += 2;
        uint32_t low = 0;
        if (readHex4(&low) && isLowSurrogate(low)) {
            *out = low;

            return true;
        }

        p = save;

        return false;
    }

    bool JsonScanner::appendUnicodeEscape(std::string *out) {
        uint32_t cp = 0;
        if (!readHex4(&cp)) return fail("bad \\u escape");

        if (isHighSurrogate(cp)) {
            uint32_t low = 0;
            cp = readLowSurrogate(&low) ? combineSurrogates(cp, low) : kReplacementCharacter;
        } else if (isLowSurrogate(cp)) {
            cp = kReplacementCharacter;
        }

        appendUtf8(out, cp);

        return true;
    }

    bool JsonScanner::appendEscape(std::string *out) {
        const char esc = p[1];
        p += 2;
        if (esc == 'u') return appendUnicodeEscape(out);

        const char c = simpleEscape(esc);
        if (!c) return fail(std::string("bad escape \\") + esc);

        out->push_back(c);

        return true;
    }

    bool JsonScanner::parseString(std::string *out) {
        if (!expect('"')) return false;

        out->clear();
        while (!eof() && *p != '"') {
            if (*p == '\\' && p + 1 < end) {
                if (!appendEscape(out)) return false;
            } else {
                out->push_back(*p++);
            }
        }

        if (eof()) return fail("unterminated string");

        ++p;

        return true;
    }
}
