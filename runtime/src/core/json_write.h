#ifndef CREACT_CORE_JSON_WRITE_H
#define CREACT_CORE_JSON_WRITE_H

#include <charconv>
#include <cmath>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace creact {
    class JsonObject {
    public:
        void string(const char *key, std::string_view value) {
            beginField(key);
            body_ += '"';
            appendEscaped(value);
            body_ += '"';
        }

        void verbatimString(const char *key, std::string_view value) {
            beginField(key);
            body_ += '"';
            appendEscapedVerbatim(value);
            body_ += '"';
        }

        void number(const char *key, float value) {
            beginField(key);
            appendChars(finiteOrZero(value));
        }

        void fixed(const char *key, float value, int decimals) {
            beginField(key);
            appendChars(finiteOrZero(value), std::chars_format::fixed, decimals);
        }

        void integer(const char *key, int32_t value) {
            beginField(key);
            appendChars(value);
        }

        void boolean(const char *key, bool value) {
            beginField(key);
            body_ += value ? "true" : "false";
        }

        void object(const char *key, const JsonObject &value) {
            beginField(key);
            body_ += value.str();
        }

        void stringArray(const char *key, std::span<const std::string> values) {
            beginField(key);
            body_ += '[';
            for (const auto &value: values) {
                if (body_.back() != '[') body_ += ',';

                body_ += '"';
                appendEscaped(value);
                body_ += '"';
            }
            body_ += ']';
        }

        std::string str() const { return body_ + '}'; }

    private:
        static float finiteOrZero(float value) { return std::isfinite(value) ? value : 0.0f; }

        void beginField(const char *key) {
            if (body_.size() > 1) body_ += ',';

            body_ += '"';
            body_ += key;
            body_ += "\":";
        }

        void appendEscaped(std::string_view text) {
            for (const char ch: text) {
                const auto c = uint8_t(ch);
                if (c < 0x20) continue;

                if (c == '"' || c == '\\') body_ += '\\';

                body_ += ch;
            }
        }

        void appendEscapedVerbatim(std::string_view text) {
            static constexpr char kHex[] = "0123456789abcdef";
            for (const char ch: text) {
                const auto c = uint8_t(ch);
                if (c == '"' || c == '\\') {
                    body_ += '\\';
                    body_ += ch;
                } else if (c == '\n') {
                    body_ += "\\n";
                } else if (c == '\r') {
                    body_ += "\\r";
                } else if (c == '\t') {
                    body_ += "\\t";
                } else if (c < 0x20) {
                    body_ += "\\u00";
                    body_ += kHex[c >> 4];
                    body_ += kHex[c & 0xF];
                } else {
                    body_ += ch;
                }
            }
        }

        template<typename... Args>
        void appendChars(Args... args) {
            char buf[64];
            const auto result = std::to_chars(buf, buf + sizeof(buf), args...);
            body_.append(buf, result.ptr);
        }

        std::string body_ = "{";
    };
}

#endif
