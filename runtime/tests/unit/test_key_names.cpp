#include "creact/creact_event.h"
#include "input/router/key_codes.h"
#include "input/router/key_names.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        struct MediaName {
            const char *sdl;
            const char *key;
            const char *code;
        };

        constexpr MediaName kSdl3MediaNames[] = {
            {"MediaPlay", "MediaPlay", "MediaPlay"},
            {"MediaPause", "MediaPause", "MediaPause"},
            {"MediaRecord", "MediaRecord", "MediaRecord"},
            {"MediaFastForward", "MediaFastForward", "MediaFastForward"},
            {"MediaRewind", "MediaRewind", "MediaRewind"},
            {"MediaTrackNext", "MediaTrackNext", "MediaTrackNext"},
            {"MediaTrackPrevious", "MediaTrackPrevious", "MediaTrackPrevious"},
            {"MediaStop", "MediaStop", "MediaStop"},
            {"MediaPlayPause", "MediaPlayPause", "MediaPlayPause"},
            {"MediaSelect", "LaunchMediaPlayer", "MediaSelect"},
            {"Wake", "WakeUp", "WakeUp"},
        };
    }

    TEST_CASE("key names: Right Alt is AltGraph only while the AltGr modifier is held") {
        CHECK(w3cKey("Right Alt", CREACT_KMOD_ALTGR) == "AltGraph");
        CHECK(w3cKey("Right Alt", CREACT_KMOD_NONE) == "Alt");
        CHECK(w3cKey("Left Alt", CREACT_KMOD_ALTGR) == "Alt");
    }

    TEST_CASE("key names: Latin-1 letters take their case from Shift and Caps Lock, signs stay as they are") {
        CHECK(w3cKey("\xC3\x84", CREACT_KMOD_NONE) == "\xC3\xA4");
        CHECK(w3cKey("\xC3\x84", CREACT_KMOD_SHIFT) == "\xC3\x84");
        CHECK(w3cKey("\xC3\x84", CREACT_KMOD_CAPS) == "\xC3\x84");
        CHECK(w3cKey("\xC3\x84", CREACT_KMOD_CAPS | CREACT_KMOD_SHIFT) == "\xC3\xA4");
        CHECK(w3cKey("\xC3\x97", CREACT_KMOD_NONE) == "\xC3\x97");
        CHECK(w3cKey("\xC3\x9F", CREACT_KMOD_SHIFT) == "\xC3\x9F");
    }

    TEST_CASE("key names: missing names become Unidentified keys and empty codes") {
        CHECK(w3cKey(nullptr, CREACT_KMOD_NONE) == "Unidentified");
        CHECK(w3cCode(nullptr, nullptr) == "");
        CHECK(w3cCode(nullptr, "A") == "KeyA");
        CHECK(w3cCode("Unknown Thing", nullptr) == "");
    }

    TEST_CASE("key names: SDL3 media and wake keys map to W3C key and code values") {
        for (const MediaName &m: kSdl3MediaNames) {
            CAPTURE(m.sdl);
            CHECK(w3cKey(m.sdl, CREACT_KMOD_NONE) == m.key);
            CHECK(w3cCode(m.sdl, m.sdl) == m.code);
        }
    }

    TEST_CASE("key names: codes the embedder already sends in W3C form pass through") {
        CHECK(w3cCode("AudioVolumeUp", "") == "AudioVolumeUp");
        CHECK(w3cCode("BrowserBack", "") == "BrowserBack");
        CHECK(w3cCode("NumpadEnter", "") == "NumpadEnter");
        CHECK(w3cCode("Numpad7", "") == "Numpad7");
        CHECK(w3cCode("Digit4", "") == "Digit4");
    }

    TEST_CASE("key names: F1 to F24 are function keys, other F names are not") {
        CHECK(w3cCode("F1", "") == "F1");
        CHECK(w3cCode("F24", "") == "F24");
        CHECK(w3cCode("F", "") == "KeyF");
        CHECK(w3cCode("F1234", "") == "");
        CHECK(w3cCode("Fx", "") == "");
    }

    TEST_CASE("key names: the text editor gets Space for a space and nothing for a missing name") {
        CHECK(editorKeyName(" ") == "Space");
        CHECK(editorKeyName(nullptr) == "");
    }
}
