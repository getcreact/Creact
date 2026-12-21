#ifndef CREACT_CORE_JSON_SCAN_H
#define CREACT_CORE_JSON_SCAN_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace creact {
    struct JsonScanner {
        const char *p;
        const char *end;
        const char *begin;
        std::string err;

        JsonScanner(const char *data, size_t len) : p(data), end(data + len), begin(data) {}

        bool eof() const { return p >= end; }

        size_t offset() const { return size_t(p - begin); }

        bool fail(std::string message) {
            err = std::move(message);

            return false;
        }

        void skipWS();

        bool expect(char c);

        bool peek(char c);

        bool matchLiteral(const char *lit);

        bool atNumber() const;

        bool parseNumber(double *out);

        bool parseString(std::string *out);

        template<class Value, class ColorT>
        bool parseScalar(Value *out, bool *outWasNull = nullptr, bool allowColor = true) {
            skipWS();
            if (outWasNull) *outWasNull = false;

            if (eof()) return fail("unexpected eof");

            if (*p == '"') {
                std::string s;
                if (!parseString(&s)) return false;

                if (const auto c = allowColor ? ColorT::parseCSS(s) : std::nullopt) *out = *c;
                else *out = std::move(s);

                return true;
            }

            if (matchLiteral("true")) {
                *out = true;

                return true;
            }

            if (matchLiteral("false")) {
                *out = false;

                return true;
            }

            if (matchLiteral("null")) {
                *out = std::monostate{};
                if (outWasNull) *outWasNull = true;

                return true;
            }

            if (atNumber()) {
                double d = 0;
                if (!parseNumber(&d)) return false;

                *out = d;

                return true;
            }

            return fail("unsupported value at byte " + std::to_string(offset()));
        }

    private:
        bool readHex4(uint32_t *out);

        bool readLowSurrogate(uint32_t *out);

        bool appendUnicodeEscape(std::string *out);

        bool appendEscape(std::string *out);
    };
}

#endif
