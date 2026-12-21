#include "input/router/key_codes.h"

#include "core/ascii.h"
#include "input/router/key_name_table.h"

#include <algorithm>
#include <optional>
#include <string_view>

namespace creact {
    namespace {
        constexpr NamePair kCodeNames[] = {
            {"Return", "Enter"},
            {"Escape", "Escape"},
            {"Backspace", "Backspace"},
            {"Tab", "Tab"},
            {"Space", "Space"},
            {"-", "Minus"},
            {"=", "Equal"},
            {"[", "BracketLeft"},
            {"]", "BracketRight"},
            {"\\", "Backslash"},
            {"#", "Backslash"},
            {";", "Semicolon"},
            {"'", "Quote"},
            {"`", "Backquote"},
            {",", "Comma"},
            {".", "Period"},
            {"/", "Slash"},
            {"CapsLock", "CapsLock"},
            {"Caps Lock", "CapsLock"},
            {"PrintScreen", "PrintScreen"},
            {"ScrollLock", "ScrollLock"},
            {"Scroll Lock", "ScrollLock"},
            {"Pause", "Pause"},
            {"Insert", "Insert"},
            {"Home", "Home"},
            {"PageUp", "PageUp"},
            {"Page Up", "PageUp"},
            {"Delete", "Delete"},
            {"End", "End"},
            {"PageDown", "PageDown"},
            {"Page Down", "PageDown"},
            {"Right", "ArrowRight"},
            {"Left", "ArrowLeft"},
            {"Down", "ArrowDown"},
            {"Up", "ArrowUp"},
            {"Numlock", "NumLock"},
            {"NumLock", "NumLock"},
            {"Keypad /", "NumpadDivide"},
            {"Keypad *", "NumpadMultiply"},
            {"Keypad -", "NumpadSubtract"},
            {"Keypad +", "NumpadAdd"},
            {"Keypad Enter", "NumpadEnter"},
            {"Keypad .", "NumpadDecimal"},
            {"Keypad =", "NumpadEqual"},
            {"Keypad ,", "NumpadComma"},
            {"NonUSBackslash", "IntlBackslash"},
            {"Application", "ContextMenu"},
            {"Menu", "ContextMenu"},
            {"Power", "Power"},
            {"Left Ctrl", "ControlLeft"},
            {"Left Shift", "ShiftLeft"},
            {"Left Alt", "AltLeft"},
            {"Left GUI", "MetaLeft"},
            {"Right Ctrl", "ControlRight"},
            {"Right Shift", "ShiftRight"},
            {"Right Alt", "AltRight"},
            {"Right GUI", "MetaRight"},
            {"Mute", "AudioVolumeMute"},
            {"VolumeUp", "AudioVolumeUp"},
            {"VolumeDown", "AudioVolumeDown"},
            {"Help", "Help"},
            {"Undo", "Undo"},
            {"Cut", "Cut"},
            {"Copy", "Copy"},
            {"Paste", "Paste"},
            {"Find", "Find"},
            {"Again", "Again"},
            {"Select", "Select"},
            {"Media Play Pause", "MediaPlayPause"},
            {"Media Stop", "MediaStop"},
            {"Media Track Next", "MediaTrackNext"},
            {"Media Track Previous", "MediaTrackPrevious"},
            {"MediaPlay", "MediaPlay"},
            {"MediaPause", "MediaPause"},
            {"MediaRecord", "MediaRecord"},
            {"MediaFastForward", "MediaFastForward"},
            {"MediaRewind", "MediaRewind"},
            {"MediaSelect", "MediaSelect"},
            {"Eject", "Eject"},
            {"AC Back", "BrowserBack"},
            {"AC Forward", "BrowserForward"},
            {"AC Home", "BrowserHome"},
            {"AC Refresh", "BrowserRefresh"},
            {"AC Search", "BrowserSearch"},
            {"AC Stop", "BrowserStop"},
            {"AC Bookmarks", "BrowserFavorites"},
            {"Sleep", "Sleep"},
            {"Wake", "WakeUp"},
        };

        bool isSingleLetter(std::string_view s) {
            return s.size() == 1 && isAsciiAlpha(s[0]);
        }

        bool isSingleDigit(std::string_view s) {
            return s.size() == 1 && isAsciiDigit(s[0]);
        }

        bool isKeypadDigit(std::string_view s) {
            return s.size() == 8 && s.starts_with("Keypad ") && isAsciiDigit(s[7]);
        }

        bool isFunctionKey(std::string_view s) {
            if (s.size() < 2 || s.size() > 3 || s[0] != 'F') return false;

            return std::all_of(s.begin() + 1, s.end(), isAsciiDigit);
        }

        bool isTableCode(std::string_view s) {
            return std::any_of(std::begin(kCodeNames), std::end(kCodeNames),
                               [s](const NamePair &p) { return p.to == s; });
        }

        bool looksLikeW3cCode(std::string_view s) {
            if (s.size() == 4 && s.starts_with("Key") && isAsciiUpper(s[3])) return true;

            if (s.size() == 6 && s.starts_with("Digit") && isAsciiDigit(s[5])) return true;

            if (s.size() == 7 && s.starts_with("Numpad") && isAsciiDigit(s[6])) return true;

            return isFunctionKey(s) || isTableCode(s);
        }

        std::string codeForName(std::string_view name) {
            if (isSingleLetter(name)) return std::string("Key") + asciiUpper(name[0]);

            if (isSingleDigit(name)) return std::string("Digit") + name[0];

            if (isKeypadDigit(name)) return std::string("Numpad") + name.back();

            if (const std::optional<std::string_view> mapped = lookupName(kCodeNames, name)) {
                return std::string(*mapped);
            }

            if (looksLikeW3cCode(name)) return std::string(name);

            return "";
        }
    }

    std::string w3cCode(const char *shellCode, const char *shellKey) {
        std::string code = codeForName(orEmpty(shellCode));
        if (!code.empty()) return code;

        return codeForName(orEmpty(shellKey));
    }
}
