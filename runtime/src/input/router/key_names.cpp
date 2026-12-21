#include "input/router/key_names.h"

#include "core/ascii.h"
#include "input/router/key_name_table.h"

#include "creact/creact_event.h"

#include <optional>
#include <string_view>

namespace creact {
    namespace {
        enum class LetterCase { Lower, Upper };

        constexpr NamePair kKeyNames[] = {
            {"Return", "Enter"},
            {"Keypad Enter", "Enter"},
            {"Space", " "},
            {"Up", "ArrowUp"},
            {"Down", "ArrowDown"},
            {"Left", "ArrowLeft"},
            {"Right", "ArrowRight"},
            {"Page Up", "PageUp"},
            {"Page Down", "PageDown"},
            {"Left Shift", "Shift"},
            {"Right Shift", "Shift"},
            {"Left Ctrl", "Control"},
            {"Right Ctrl", "Control"},
            {"Left Alt", "Alt"},
            {"Right Alt", "Alt"},
            {"Left GUI", "Meta"},
            {"Right GUI", "Meta"},
            {"Left Windows", "Meta"},
            {"Right Windows", "Meta"},
            {"Left Meta", "Meta"},
            {"Right Meta", "Meta"},
            {"Caps Lock", "CapsLock"},
            {"Numlock", "NumLock"},
            {"Num Lock", "NumLock"},
            {"Scroll Lock", "ScrollLock"},
            {"Print Screen", "PrintScreen"},
            {"Application", "ContextMenu"},
            {"Menu", "ContextMenu"},
            {"Keypad 0", "0"},
            {"Keypad 1", "1"},
            {"Keypad 2", "2"},
            {"Keypad 3", "3"},
            {"Keypad 4", "4"},
            {"Keypad 5", "5"},
            {"Keypad 6", "6"},
            {"Keypad 7", "7"},
            {"Keypad 8", "8"},
            {"Keypad 9", "9"},
            {"Keypad /", "/"},
            {"Keypad *", "*"},
            {"Keypad -", "-"},
            {"Keypad +", "+"},
            {"Keypad .", "."},
            {"Keypad =", "="},
            {"Keypad ,", ","},
            {"Mute", "AudioVolumeMute"},
            {"VolumeUp", "AudioVolumeUp"},
            {"VolumeDown", "AudioVolumeDown"},
            {"Media Play", "MediaPlay"},
            {"Media Pause", "MediaPause"},
            {"Media Play Pause", "MediaPlayPause"},
            {"AudioPlay", "MediaPlayPause"},
            {"Media Stop", "MediaStop"},
            {"AudioStop", "MediaStop"},
            {"Media Track Next", "MediaTrackNext"},
            {"AudioNext", "MediaTrackNext"},
            {"Media Track Previous", "MediaTrackPrevious"},
            {"AudioPrev", "MediaTrackPrevious"},
            {"Media Fast Forward", "MediaFastForward"},
            {"Media Rewind", "MediaRewind"},
            {"Media Record", "MediaRecord"},
            {"MediaSelect", "LaunchMediaPlayer"},
            {"AC Back", "BrowserBack"},
            {"AC Forward", "BrowserForward"},
            {"AC Home", "BrowserHome"},
            {"AC Refresh", "BrowserRefresh"},
            {"AC Search", "BrowserSearch"},
            {"AC Stop", "BrowserStop"},
            {"AC Bookmarks", "BrowserFavorites"},
            {"Sleep", "Standby"},
            {"Wake", "WakeUp"},
            {"ModeSwitch", "ModeChange"},
        };

        constexpr NamePair kEditorNames[] = {
            {"Enter", "Return"},   {" ", "Space"},        {"ArrowUp", "Up"},
            {"ArrowDown", "Down"}, {"ArrowLeft", "Left"}, {"ArrowRight", "Right"},
        };

        std::optional<LetterCase> latin1LetterCase(std::string_view s) {
            if (s.size() != 2 || static_cast<unsigned char>(s[0]) != 0xC3) return std::nullopt;

            const unsigned char c = static_cast<unsigned char>(s[1]);
            if (c == 0x97 || c == 0xB7 || c == 0x9F) return std::nullopt;

            if (c >= 0x80 && c <= 0x9E) return LetterCase::Upper;

            if (c >= 0xA0 && c <= 0xBE) return LetterCase::Lower;

            return std::nullopt;
        }

        bool isCaseableLetter(std::string_view name) {
            if (name.size() == 1) return isAsciiUpper(name[0]);

            return latin1LetterCase(name) == LetterCase::Upper;
        }

        LetterCase wantedCase(uint16_t modifiers) {
            const bool shift = (modifiers & CREACT_KMOD_SHIFT) != 0;
            const bool caps = (modifiers & CREACT_KMOD_CAPS) != 0;

            return shift != caps ? LetterCase::Upper : LetterCase::Lower;
        }

        void setLatin1Case(std::string &letter, LetterCase want) {
            if (latin1LetterCase(letter) == want) return;

            const unsigned char trail = static_cast<unsigned char>(letter[1]);
            letter[1] = char(want == LetterCase::Upper ? trail - 0x20 : trail + 0x20);
        }

        std::string caseLetter(std::string_view name, uint16_t modifiers) {
            const LetterCase want = wantedCase(modifiers);
            std::string out(name);
            if (name.size() == 1) out[0] = want == LetterCase::Upper ? asciiUpper(out[0]) : asciiLower(out[0]);
            else setLatin1Case(out, want);

            return out;
        }

        bool isAltGraph(std::string_view name, uint16_t modifiers) {
            return name == "Right Alt" && (modifiers & CREACT_KMOD_ALTGR) != 0;
        }
    }

    std::string w3cKey(const char *shellKey, uint16_t modifiers) {
        const std::string_view name = orEmpty(shellKey);
        if (name.empty()) return "Unidentified";

        if (isAltGraph(name, modifiers)) return "AltGraph";

        if (const std::optional<std::string_view> mapped = lookupName(kKeyNames, name)) return std::string(*mapped);

        if (isCaseableLetter(name)) return caseLetter(name, modifiers);

        return std::string(name);
    }

    std::string editorKeyName(const char *shellKey) {
        const std::string_view name = orEmpty(shellKey);
        if (const std::optional<std::string_view> mapped = lookupName(kEditorNames, name)) return std::string(*mapped);

        if (name.size() == 1 && isAsciiLower(name[0])) return std::string(1, asciiUpper(name[0]));

        return std::string(name);
    }
}
