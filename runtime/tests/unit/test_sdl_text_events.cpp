#include <doctest/doctest.h>

#include "creact/creact_sdl.h"

#include <SDL3/SDL.h>

#include <cstddef>
#include <cstring>
#include <string>

namespace creact::test {
    namespace {
        constexpr size_t kTextCapacity = sizeof(creact_text_event::text);

        size_t utf8SequenceLength(unsigned char lead) {
            if (lead < 0x80) return 1;

            if (lead < 0xE0) return 2;

            if (lead < 0xF0) return 3;

            return 4;
        }

        bool endsOnCodepointBoundary(const std::string &s) {
            size_t i = 0;
            while (i < s.size()) {
                const size_t len = utf8SequenceLength(static_cast<unsigned char>(s[i]));
                if (i + len > s.size()) return false;

                i += len;
            }

            return true;
        }

        creact_event translate(const SDL_Event &ev) {
            creact_event out{};
            creact_event_from_sdl(&ev, 1.0f, &out);

            return out;
        }
    }

    TEST_CASE("sdl text events: overlong committed text is cut on a codepoint boundary") {
        std::string text = (kTextCapacity - 1) % 2 == 0 ? "a" : "";
        while (text.size() < kTextCapacity + 8) text += "\xC3\xA9";

        SDL_Event ev{};
        ev.type = SDL_EVENT_TEXT_INPUT;
        ev.text.text = text.c_str();
        const creact_event out = translate(ev);
        const std::string got = out.data.text.text;

        CHECK(got.size() == kTextCapacity - 2);
        CHECK(endsOnCodepointBoundary(got));
        CHECK(text.compare(0, got.size(), got) == 0);
    }

    TEST_CASE("sdl text events: composition offsets are converted from codepoints to bytes") {
        SDL_Event ev{};
        ev.type = SDL_EVENT_TEXT_EDITING;
        ev.edit.text = "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E";
        ev.edit.start = 1;
        ev.edit.length = 1;

        const creact_event out = translate(ev);

        CHECK(out.data.text.cursor == 3);
        CHECK(out.data.text.length == 3);
    }

    TEST_CASE("sdl text events: composition offsets past a cut are clamped to the kept text") {
        std::string text;
        while (text.size() < kTextCapacity + 8) text += "\xE6\x97\xA5";
        const int codepoints = int(text.size() / 3);

        SDL_Event ev{};
        ev.type = SDL_EVENT_TEXT_EDITING;
        ev.edit.text = text.c_str();
        ev.edit.start = codepoints - 1;
        ev.edit.length = 1;
        const creact_event out = translate(ev);
        const int kept = int(std::strlen(out.data.text.text));

        CHECK(out.data.text.cursor == kept);
        CHECK(out.data.text.length == 0);
    }

    TEST_CASE("sdl text events: a long text commit is split across events on codepoint boundaries") {
        std::string text = "a";
        while (text.size() < 2 * kTextCapacity + 40) text += "\xE6\x97\xA5";

        SDL_Event ev{};
        ev.type = SDL_EVENT_TEXT_INPUT;
        ev.text.text = text.c_str();
        creact_event out[8]{};
        const size_t count = creact_events_from_sdl(&ev, 1.0f, out, 8);

        REQUIRE(count == 3);
        std::string joined;
        for (size_t i = 0; i < count; ++i) {
            const std::string chunk = out[i].data.text.text;
            CHECK(out[i].type == CREACT_EVENT_TEXT_INPUT);
            CHECK(chunk.size() < kTextCapacity);
            CHECK(endsOnCodepointBoundary(chunk));
            joined += chunk;
        }

        CHECK(joined == text);
    }

    TEST_CASE("sdl text events: a split commit stops at the caller's capacity") {
        const std::string text(3 * kTextCapacity, 'x');

        SDL_Event ev{};
        ev.type = SDL_EVENT_TEXT_INPUT;
        ev.text.text = text.c_str();
        creact_event out[2]{};

        CHECK(creact_events_from_sdl(&ev, 1.0f, out, 2) == 2);
        CHECK(std::strlen(out[1].data.text.text) == kTextCapacity - 1);
    }
}
