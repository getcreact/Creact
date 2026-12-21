#include "layout/text_chars.h"

namespace creact::text_chars {
    namespace {
        bool in(uint32_t cp, uint32_t lo, uint32_t hi) {
            return cp >= lo && cp <= hi;
        }

        bool inIdeographicBlock(uint32_t cp) {
            if (cp < 0x2600) return false;

            return in(cp, 0x2600, 0x27BF) || in(cp, 0x2E80, 0x2FFF) || in(cp, 0x3003, 0x3004) ||
                   in(cp, 0x3006, 0x3007) || in(cp, 0x3012, 0x3013) || in(cp, 0x3020, 0x3029) ||
                   in(cp, 0x3030, 0x303A) || in(cp, 0x3041, 0x3096) || in(cp, 0x309F, 0x30FF) ||
                   in(cp, 0x3105, 0x312F) || in(cp, 0x3131, 0x318E) || in(cp, 0x3190, 0x31FF) ||
                   in(cp, 0x3200, 0x33FF) || in(cp, 0x3400, 0x4DBF) || in(cp, 0x4E00, 0x9FFF) ||
                   in(cp, 0xA000, 0xA4CF) || in(cp, 0xAC00, 0xD7A3) || in(cp, 0xF900, 0xFAFF) ||
                   in(cp, 0xFE30, 0xFE4F) || in(cp, 0xFF01, 0xFF60) || in(cp, 0xFFE0, 0xFFE6) ||
                   in(cp, 0x1F000, 0x1FAFF) || in(cp, 0x20000, 0x3FFFD);
        }
    }

    bool isIgnorable(uint32_t cp) {
        if (cp < 0x00AD) return false;

        return cp == 0x00AD || cp == 0x034F || cp == 0x061C || cp == 0x180E || in(cp, 0x200B, 0x200F) ||
               in(cp, 0x202A, 0x202E) || in(cp, 0x2060, 0x206F) || cp == 0xFEFF || in(cp, 0xFE00, 0xFE0F) ||
               in(cp, 0xFFF0, 0xFFF8) || in(cp, 0x1BCA0, 0x1BCA3) || in(cp, 0x1D173, 0x1D17A) ||
               in(cp, 0xE0000, 0xE0FFF);
    }

    bool isIdeographic(uint32_t cp) {
        return inIdeographicBlock(cp) && !noBreakBefore(cp) && !noBreakAfter(cp);
    }

    bool noBreakBefore(uint32_t cp) {
        switch (cp) {
            case ')':
            case ']':
            case '}':
            case ',':
            case '.':
            case ':':
            case ';':
            case '!':
            case '?':
            case 0x00BB:
            case 0x2019:
            case 0x201D:
            case 0x203A:
            case 0x2026:
            case 0x2025:
            case 0x00B0:
            case 0x2030:
            case 0x2032:
            case 0x2033:
            case 0x2103:
            case 0x0025:
            case 0x3001:
            case 0x3002:
            case 0x3005:
            case 0x3009:
            case 0x300B:
            case 0x300D:
            case 0x300F:
            case 0x3011:
            case 0x3015:
            case 0x3017:
            case 0x3019:
            case 0x301B:
            case 0x301C:
            case 0x301E:
            case 0x301F:
            case 0x303B:
            case 0x3041:
            case 0x3043:
            case 0x3045:
            case 0x3047:
            case 0x3049:
            case 0x3063:
            case 0x3083:
            case 0x3085:
            case 0x3087:
            case 0x308E:
            case 0x3095:
            case 0x3096:
            case 0x309B:
            case 0x309C:
            case 0x309D:
            case 0x309E:
            case 0x30A0:
            case 0x30A1:
            case 0x30A3:
            case 0x30A5:
            case 0x30A7:
            case 0x30A9:
            case 0x30C3:
            case 0x30E3:
            case 0x30E5:
            case 0x30E7:
            case 0x30EE:
            case 0x30F5:
            case 0x30F6:
            case 0x30FB:
            case 0x30FC:
            case 0x30FD:
            case 0x30FE:
            case 0xFF01:
            case 0xFF09:
            case 0xFF0C:
            case 0xFF0E:
            case 0xFF1A:
            case 0xFF1B:
            case 0xFF1F:
            case 0xFF3D:
            case 0xFF5D:
            case 0xFF60:
            case 0xFF61:
            case 0xFF63:
            case 0xFF64:
            case 0xFF65:
            case 0xFF05:
            case '-':
            case '|':
            case 0x058A:
            case 0x05BE:
            case 0x2010:
            case 0x2012:
            case 0x2013: return true;
            default: return false;
        }
    }

    bool noBreakAfter(uint32_t cp) {
        switch (cp) {
            case '(':
            case '[':
            case '{':
            case 0x00AB:
            case 0x2018:
            case 0x201A:
            case 0x201C:
            case 0x201E:
            case 0x2039:
            case 0x00BF:
            case 0x00A1:
            case 0x3008:
            case 0x300A:
            case 0x300C:
            case 0x300E:
            case 0x3010:
            case 0x3014:
            case 0x3016:
            case 0x3018:
            case 0x301A:
            case 0x301D:
            case 0xFF08:
            case 0xFF3B:
            case 0xFF5B:
            case 0xFF5F:
            case 0xFF62:
            case '$':
            case 0x00A3:
            case 0x00A5:
            case 0x20AC:
            case 0xFF04: return true;
            default: return false;
        }
    }

    bool isGlue(uint32_t cp) {
        return cp == 0x00A0 || cp == 0x202F || cp == 0x2007 || cp == 0x2011 || cp == 0x2060 || cp == 0xFEFF ||
               cp == 0x0F0C;
    }

    bool isOtherBreakableSpace(uint32_t cp) {
        return (in(cp, 0x2000, 0x200A) && cp != 0x2007) || cp == 0x205F || cp == 0x3000 || cp == 0x1680;
    }

    bool isWordSeparator(uint32_t cp) {
        return cp == 0x0020 || cp == 0x00A0 || cp == 0x1361 || cp == 0x10100 || cp == 0x10101 || cp == 0x1039F ||
               cp == 0x1091F;
    }

    bool isBreakAfterDash(uint32_t cp) {
        return cp == '-' || cp == 0x2010 || cp == 0x2012 || cp == 0x2013 || cp == 0x2014 || cp == 0x058A ||
               cp == 0x05BE || cp == '|' || cp == 0x2E3A || cp == 0x2E3B;
    }

    bool isAsciiDigit(uint32_t cp) {
        return cp >= '0' && cp <= '9';
    }

    bool isLetter(uint32_t cp) {
        if (in(cp, 'a', 'z') || in(cp, 'A', 'Z')) return true;

        if (in(cp, 0x00C0, 0x024F)) return cp != 0x00D7 && cp != 0x00F7;

        return in(cp, 0x0370, 0x03FF) || in(cp, 0x0400, 0x052F) || in(cp, 0x0531, 0x058F) || in(cp, 0x05D0, 0x05EA) ||
               in(cp, 0x0620, 0x064A) || in(cp, 0x1E00, 0x1FFF) || isIdeographic(cp);
    }
}
