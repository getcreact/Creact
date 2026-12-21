#include "platform/sdl_key_events.h"

#include "core/utf8.h"

#include <SDL3/SDL.h>

namespace creact {
    namespace {
        SDL_Keycode typedKey(const SDL_KeyboardEvent &k) {
            if ((k.mod & SDL_KMOD_SHIFT) == 0) return k.key;

            const SDL_Keycode shifted = SDL_GetKeyFromScancode(k.scancode, k.mod, false);

            return shifted != SDLK_UNKNOWN ? shifted : k.key;
        }
    }

    uint16_t modsFromSDL(SDL_Keymod mod) {
        uint16_t out = CREACT_KMOD_NONE;
        if (mod & SDL_KMOD_SHIFT) out |= CREACT_KMOD_SHIFT;

        if (mod & SDL_KMOD_CTRL) out |= CREACT_KMOD_CTRL;

        if (mod & SDL_KMOD_ALT) out |= CREACT_KMOD_ALT;

        if (mod & SDL_KMOD_GUI) out |= CREACT_KMOD_META;

        if (mod & SDL_KMOD_CAPS) out |= CREACT_KMOD_CAPS;

        if (mod & SDL_KMOD_NUM) out |= CREACT_KMOD_NUM;

        if (mod & SDL_KMOD_MODE) out |= CREACT_KMOD_ALTGR;

        return out;
    }

    uint16_t currentMods() {
        return modsFromSDL(SDL_GetModState());
    }

    bool fillKey(Uint32 sdlType, const SDL_KeyboardEvent &k, creact_event *out) {
        out->type = sdlType == SDL_EVENT_KEY_DOWN ? CREACT_EVENT_KEY_DOWN : CREACT_EVENT_KEY_UP;
        out->surface_id = k.windowID;
        copyUtf8Truncated(out->data.key.key, sizeof(out->data.key.key), SDL_GetKeyName(typedKey(k)));
        copyUtf8Truncated(out->data.key.code, sizeof(out->data.key.code), SDL_GetScancodeName(k.scancode));
        out->data.key.keycode = uint32_t(k.key);
        out->data.key.scancode = uint32_t(k.scancode);
        out->data.key.modifiers = modsFromSDL(k.mod);
        out->data.key.repeat = k.repeat ? 1 : 0;

        return true;
    }

    const char *fillTextInputChunk(const SDL_TextInputEvent &t, const char *chunk, creact_event *out) {
        out->type = CREACT_EVENT_TEXT_INPUT;
        out->surface_id = t.windowID;
        out->data.text.cursor = -1;
        out->data.text.length = -1;

        return chunk + copyUtf8Truncated(out->data.text.text, sizeof(out->data.text.text), chunk);
    }

    bool fillTextEditing(const SDL_TextEditingEvent &e, creact_event *out) {
        out->type = CREACT_EVENT_TEXT_EDITING;
        out->surface_id = e.windowID;
        copyUtf8Truncated(out->data.text.text, sizeof(out->data.text.text), e.text);
        const bool hasSelection = e.start >= 0 && e.length >= 0;
        out->data.text.cursor = e.start < 0 ? -1 : utf8ByteOffset(out->data.text.text, e.start);
        out->data.text.length = hasSelection
                                    ? utf8ByteOffset(out->data.text.text, e.start + e.length) - out->data.text.cursor
                                    : -1;

        return true;
    }
}
