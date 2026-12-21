#include "text_edit/text_boundaries.h"

#include "core/grapheme.h"
#include "core/utf8.h"

#include <algorithm>
#include <cstdint>

namespace creact::text_edit {
    namespace {
        constexpr unsigned char kDelete = 0x7F;
        constexpr int kMaxContinuations = 3;

        struct Decoded {
            uint32_t cp = 0;
            size_t next = 0;
        };

        Decoded decodeAt(std::string_view s, size_t byte) {
            const char *cursor = s.data() + byte;
            const uint32_t cp = decodeUtf8(cursor, s.data() + s.size());

            return Decoded{cp, size_t(cursor - s.data())};
        }

        size_t leadByteFrom(std::string_view s, size_t byte) {
            for (int i = 0; i < kMaxContinuations && byte > 0 && isUtf8Continuation(uint8_t(s[byte])); ++i) {
                --byte;
            }

            return byte;
        }

        size_t prevCodepoint(std::string_view s, size_t byte) {
            if (byte == 0) return 0;

            const size_t start = leadByteFrom(s, byte - 1);

            return decodeAt(s, start).next == byte ? start : byte - 1;
        }

        size_t codepointStart(std::string_view s, size_t byte) {
            if (byte >= s.size()) return s.size();

            const size_t start = leadByteFrom(s, byte);

            return start != byte && decodeAt(s, start).next > byte ? start : byte;
        }

        int regionalIndicatorsEndingAt(std::string_view s, size_t byte) {
            int n = 0;
            while (byte > 0) {
                const size_t prev = prevCodepoint(s, byte);
                if (!isRegionalIndicator(codepointAt(s, prev))) break;

                ++n;
                byte = prev;
            }

            return n;
        }

        GraphemeTail graphemeTailAt(std::string_view s, size_t byte) {
            return GraphemeTail{codepointAt(s, prevCodepoint(s, byte)), regionalIndicatorsEndingAt(s, byte)};
        }

        bool isBoundaryAt(std::string_view s, size_t byte) {
            if (byte == 0 || byte >= s.size()) return true;

            return !continuesGrapheme(graphemeTailAt(s, byte), codepointAt(s, byte));
        }

        size_t boundaryAtOrBefore(std::string_view s, size_t at) {
            while (!isBoundaryAt(s, at)) at = prevCodepoint(s, at);

            return at;
        }
    }

    uint32_t codepointAt(std::string_view s, size_t byte) {
        return byte < s.size() ? decodeAt(s, byte).cp : 0;
    }

    size_t snapToBoundary(std::string_view s, size_t byte) {
        return boundaryAtOrBefore(s, codepointStart(s, std::min(byte, s.size())));
    }

    size_t nextBoundary(std::string_view s, size_t byte) {
        if (byte >= s.size()) return s.size();

        Decoded d = decodeAt(s, byte);
        GraphemeTail tail = extendGrapheme({}, d.cp);
        size_t at = d.next;
        while (at < s.size()) {
            d = decodeAt(s, at);
            if (!continuesGrapheme(tail, d.cp)) break;

            tail = extendGrapheme(tail, d.cp);
            at = d.next;
        }

        return at;
    }

    size_t prevBoundary(std::string_view s, size_t byte) {
        return boundaryAtOrBefore(s, prevCodepoint(s, std::min(byte, s.size())));
    }

    size_t clusterCount(std::string_view s, size_t byte) {
        const size_t end = std::min(byte, s.size());
        size_t n = 0;
        for (size_t at = 0; at < end; at = nextBoundary(s, at)) ++n;

        return n;
    }

    size_t byteForCluster(std::string_view s, size_t index) {
        size_t at = 0;
        for (size_t i = 0; i < index && at < s.size(); ++i) at = nextBoundary(s, at);

        return at;
    }

    int utf16Units(std::string_view s, size_t byte) {
        const size_t end = std::min(byte, s.size());
        int units = 0;
        for (size_t at = 0; at < end;) {
            const Decoded d = decodeAt(s, at);
            units += utf16Length(d.cp);
            at = d.next;
        }

        return units;
    }

    size_t utf16PrefixBytes(std::string_view s, int units) {
        size_t at = 0;
        for (int seen = 0; at < s.size();) {
            const Decoded d = decodeAt(s, at);
            seen += utf16Length(d.cp);
            if (seen > units) break;

            at = d.next;
        }

        return at;
    }

    size_t byteForUtf16(std::string_view s, int units) {
        return snapToBoundary(s, utf16PrefixBytes(s, units));
    }

    size_t lineStart(std::string_view s, size_t byte) {
        const size_t at = std::min(byte, s.size());
        if (at == 0) return 0;

        const size_t nl = s.rfind('\n', at - 1);

        return nl == std::string_view::npos ? 0 : nl + 1;
    }

    size_t lineEnd(std::string_view s, size_t byte) {
        const size_t nl = s.find('\n', std::min(byte, s.size()));

        return nl == std::string_view::npos ? s.size() : nl;
    }

    std::string stripControls(std::string_view s, bool keepNewlines, bool keepTabs) {
        std::string out;
        out.reserve(s.size());
        for (const char ch: s) {
            const auto c = uint8_t(ch);
            const bool control = c < 0x20 || c == kDelete;
            if (!control || (c == '\n' && keepNewlines) || (c == '\t' && keepTabs)) out.push_back(ch);
        }

        return out;
    }

    std::string normalizeNewlines(std::string_view s) {
        std::string out;
        out.reserve(s.size());
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] != '\r') {
                out.push_back(s[i]);
                continue;
            }

            out.push_back('\n');
            if (i + 1 < s.size() && s[i + 1] == '\n') ++i;
        }

        return out;
    }
}
