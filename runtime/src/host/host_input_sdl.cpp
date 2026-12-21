#include "host/host_input.h"

#include "core/math.h"

#include <SDL3/SDL.h>

namespace creact {
    namespace {
#if defined(__linux__) && !defined(__ANDROID__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
        constexpr bool kPrimarySelectionPlatform = true;
#else
        constexpr bool kPrimarySelectionPlatform = false;
#endif

        SDL_TextInputType sdlTextInputType(const text_edit::InputHints &h) {
            using text_edit::InputMode;
            const bool numeric = h.mode == InputMode::Decimal || h.mode == InputMode::Numeric ||
                                 h.mode == InputMode::Tel;
            if (h.secure) {
                return numeric ? SDL_TEXTINPUT_TYPE_NUMBER_PASSWORD_HIDDEN : SDL_TEXTINPUT_TYPE_TEXT_PASSWORD_HIDDEN;
            }

            if (numeric) return SDL_TEXTINPUT_TYPE_NUMBER;

            return h.mode == InputMode::Email ? SDL_TEXTINPUT_TYPE_TEXT_EMAIL : SDL_TEXTINPUT_TYPE_TEXT;
        }

        SDL_Capitalization sdlCapitalization(text_edit::AutoCapitalize c) {
            switch (c) {
                case text_edit::AutoCapitalize::None: return SDL_CAPITALIZE_NONE;
                case text_edit::AutoCapitalize::Words: return SDL_CAPITALIZE_WORDS;
                case text_edit::AutoCapitalize::Characters: return SDL_CAPITALIZE_LETTERS;
                case text_edit::AutoCapitalize::Sentences: break;
            }

            return SDL_CAPITALIZE_SENTENCES;
        }
    }

    float HostInput::computePointerPixelDensity() const {
        auto *window = static_cast<SDL_Window *>(info_.nativeWindow);
        if (!window) return positiveOrOne(info_.deviceScale);

        int uw = 0, uh = 0, pw = 0, ph = 0;
        if (!SDL_GetWindowSize(window, &uw, &uh) || uw <= 0) return 1.0f;

        if (!SDL_GetWindowSizeInPixels(window, &pw, &ph) || pw <= 0) return 1.0f;

        return float(pw) / float(uw);
    }

    float HostInput::pointerPixelDensity() {
        if (!pointerDensityValid_) {
            pointerDensity_ = computePointerPixelDensity();
            pointerDensityValid_ = true;
        }

        return pointerDensity_;
    }

    void HostInput::sdlTextInput(bool active, float x, float y, float w, float h, float caret) {
        auto *window = static_cast<SDL_Window *>(info_.nativeWindow);
        if (!window) return;

        if (!active) {
            if (SDL_TextInputActive(window)) SDL_StopTextInput(window);

            return;
        }

        const text_edit::InputHints &hints = textInputArea_.hints;
        if (SDL_TextInputActive(window) && hints != sdlStartedHints_) SDL_StopTextInput(window);

        const float s = pointerPixelDensity();
        const SDL_Rect r{int(x / s), int(y / s), int(w / s), int(h / s)};
        SDL_SetTextInputArea(window, &r, int(caret / s));
        if (SDL_TextInputActive(window)) return;

        const SDL_PropertiesID props = SDL_CreateProperties();
        SDL_SetNumberProperty(props, SDL_PROP_TEXTINPUT_TYPE_NUMBER, sdlTextInputType(hints));
        SDL_SetNumberProperty(props, SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER, sdlCapitalization(hints.capitalize));
        SDL_SetBooleanProperty(props, SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN, hints.autocorrect);
        SDL_SetBooleanProperty(props, SDL_PROP_TEXTINPUT_MULTILINE_BOOLEAN, hints.multiline);
        SDL_StartTextInputWithProperties(window, props);
        SDL_DestroyProperties(props);
        sdlStartedHints_ = hints;
    }

    ClipboardSink HostInput::sdlClipboard() {
        ClipboardSink sink;
        sink.write = [](const char *utf8) { return SDL_SetClipboardText(utf8); };
        sink.read = [](ClipboardReadDone done) {
            char *text = SDL_HasClipboardText() ? SDL_GetClipboardText() : nullptr;
            done(text ? text : "", text != nullptr);
            SDL_free(text);
        };

        return sink;
    }

    ClipboardSink HostInput::sdlPrimarySelection() {
        if (!kPrimarySelectionPlatform) return {};

        ClipboardSink sink;
        sink.write = [](const char *utf8) { return SDL_SetPrimarySelectionText(utf8); };
        sink.read = [](ClipboardReadDone done) {
            char *text = SDL_HasPrimarySelectionText() ? SDL_GetPrimarySelectionText() : nullptr;
            done(text ? text : "", text != nullptr);
            SDL_free(text);
        };

        return sink;
    }
}
