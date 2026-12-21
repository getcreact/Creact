#include <doctest/doctest.h>

#include "skipped_cases.h"

#include "creact/creact_sdl.h"

#include <SDL3/SDL.h>

#include <string>

namespace creact::test {
    namespace {
        creact_event translate(const SDL_Event &ev) {
            creact_event out{};
            creact_event_from_sdl(&ev, 1.0f, &out);

            return out;
        }
    }

    TEST_CASE("sdl event shim: mouse events synthesised from touch are dropped") {
        SDL_Event ev{};
        creact_event out{};

        ev.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        ev.button.which = SDL_TOUCH_MOUSEID;
        ev.button.button = SDL_BUTTON_LEFT;
        CHECK_FALSE(creact_event_from_sdl(&ev, 1.0f, &out));

        ev = SDL_Event{};
        ev.type = SDL_EVENT_MOUSE_MOTION;
        ev.motion.which = SDL_TOUCH_MOUSEID;
        CHECK_FALSE(creact_event_from_sdl(&ev, 1.0f, &out));

        ev = SDL_Event{};
        ev.type = SDL_EVENT_MOUSE_BUTTON_UP;
        ev.button.which = 0;
        ev.button.button = SDL_BUTTON_LEFT;
        CHECK(creact_event_from_sdl(&ev, 1.0f, &out));
        CHECK(out.type == CREACT_EVENT_POINTER_UP);
    }

    TEST_CASE("sdl event shim: touch events synthesised from the mouse are dropped") {
        SDL_Event ev{};
        creact_event out{};
        ev.type = SDL_EVENT_FINGER_DOWN;
        ev.tfinger.touchID = SDL_MOUSE_TOUCHID;

        CHECK_FALSE(creact_event_from_sdl(&ev, 1.0f, &out));
    }

    TEST_CASE("sdl event shim: touch events synthesised from a pen are dropped, since the pen already moves the mouse") {
        SDL_Event ev{};
        creact_event out{};
        ev.type = SDL_EVENT_FINGER_DOWN;
        ev.tfinger.touchID = SDL_PEN_TOUCHID;

        CHECK_FALSE(creact_event_from_sdl(&ev, 1.0f, &out));
    }

    TEST_CASE("sdl event shim: app lifecycle events pair suspend with resume") {
        SDL_Event ev{};
        ev.type = SDL_EVENT_DID_ENTER_BACKGROUND;
        CHECK(translate(ev).type == CREACT_EVENT_APP_WILL_SUSPEND);

        ev.type = SDL_EVENT_DID_ENTER_FOREGROUND;
        CHECK(translate(ev).type == CREACT_EVENT_APP_DID_RESUME);

        ev.type = SDL_EVENT_WILL_ENTER_FOREGROUND;
        CHECK(translate(ev).type == CREACT_EVENT_APP_FOREGROUND);

        ev.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
        CHECK(translate(ev).type == CREACT_EVENT_APP_BACKGROUND);
    }

    TEST_CASE("sdl event shim: key repeat is carried through") {
        SDL_Event ev{};
        ev.type = SDL_EVENT_KEY_DOWN;
        ev.key.key = SDLK_A;
        ev.key.scancode = SDL_SCANCODE_A;
        ev.key.repeat = true;

        CHECK(translate(ev).data.key.repeat == 1);
    }

    TEST_CASE("sdl event shim: a shifted symbol key reports the character it types") {
        SDL_Event ev{};
        ev.type = SDL_EVENT_KEY_DOWN;
        ev.key.key = SDLK_SLASH;
        ev.key.scancode = SDL_SCANCODE_SLASH;
        CHECK(std::string(translate(ev).data.key.key) == "/");

        ev.key.mod = SDL_KMOD_LSHIFT;
        CHECK(std::string(translate(ev).data.key.key) == "?");

        ev.key.key = SDLK_1;
        ev.key.scancode = SDL_SCANCODE_1;
        CHECK(std::string(translate(ev).data.key.key) == "!");
    }

    TEST_CASE("sdl event shim: a touch without a window maps onto the application's window") {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            CREACT_SKIP_CASE(Other, std::string("dummy video driver unavailable: ") + SDL_GetError());
        }

        SDL_Window *win = SDL_CreateWindow("touch", 200, 100, 0);
        REQUIRE(win);
        int pixelW = 0;
        int pixelH = 0;
        SDL_GetWindowSizeInPixels(win, &pixelW, &pixelH);

        SDL_Event ev{};
        ev.type = SDL_EVENT_FINGER_DOWN;
        ev.tfinger.windowID = 0;
        ev.tfinger.x = 0.5f;
        ev.tfinger.y = 0.5f;
        const creact_event out = translate(ev);

        CHECK(out.data.pointer.x == doctest::Approx(float(pixelW) * 0.5f));
        CHECK(out.data.pointer.y == doctest::Approx(float(pixelH) * 0.5f));

        SDL_DestroyWindow(win);
        SDL_Quit();
        SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
    }

    TEST_CASE("sdl event shim: an event that fits in one creact event translates to exactly one") {
        SDL_Event ev{};
        ev.type = SDL_EVENT_TEXT_INPUT;
        ev.text.text = "hi";
        creact_event out[4]{};
        CHECK(creact_events_from_sdl(&ev, 1.0f, out, 4) == 1);
        CHECK(std::string(out[0].data.text.text) == "hi");

        ev = SDL_Event{};
        ev.type = SDL_EVENT_KEY_DOWN;
        ev.key.key = SDLK_A;
        CHECK(creact_events_from_sdl(&ev, 1.0f, out, 4) == 1);
        CHECK(out[0].type == CREACT_EVENT_KEY_DOWN);

        ev = SDL_Event{};
        ev.type = SDL_EVENT_POLL_SENTINEL;
        CHECK(creact_events_from_sdl(&ev, 1.0f, out, 4) == 0);
        CHECK(creact_events_from_sdl(&ev, 1.0f, out, 0) == 0);
    }
}
