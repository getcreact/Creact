#include "creact/creact_sdl.h"

#include <SDL3/SDL.h>

#include <array>
#include <optional>

namespace {
    SDL_SystemCursor sdlCursorFor(creact_cursor shape) {
        switch (shape) {
            case CREACT_CURSOR_POINTER: return SDL_SYSTEM_CURSOR_POINTER;
            case CREACT_CURSOR_TEXT: return SDL_SYSTEM_CURSOR_TEXT;
            case CREACT_CURSOR_CROSSHAIR:
            case CREACT_CURSOR_ZOOM_IN:
            case CREACT_CURSOR_ZOOM_OUT: return SDL_SYSTEM_CURSOR_CROSSHAIR;
            case CREACT_CURSOR_WAIT: return SDL_SYSTEM_CURSOR_WAIT;
            case CREACT_CURSOR_PROGRESS:
            case CREACT_CURSOR_HELP: return SDL_SYSTEM_CURSOR_PROGRESS;
            case CREACT_CURSOR_MOVE:
            case CREACT_CURSOR_ALL_SCROLL:
            case CREACT_CURSOR_GRAB:
            case CREACT_CURSOR_GRABBING: return SDL_SYSTEM_CURSOR_MOVE;
            case CREACT_CURSOR_NOT_ALLOWED: return SDL_SYSTEM_CURSOR_NOT_ALLOWED;
            case CREACT_CURSOR_NS_RESIZE:
            case CREACT_CURSOR_ROW_RESIZE: return SDL_SYSTEM_CURSOR_NS_RESIZE;
            case CREACT_CURSOR_EW_RESIZE:
            case CREACT_CURSOR_COL_RESIZE: return SDL_SYSTEM_CURSOR_EW_RESIZE;
            case CREACT_CURSOR_NESW_RESIZE: return SDL_SYSTEM_CURSOR_NESW_RESIZE;
            case CREACT_CURSOR_NWSE_RESIZE: return SDL_SYSTEM_CURSOR_NWSE_RESIZE;
            case CREACT_CURSOR_N_RESIZE: return SDL_SYSTEM_CURSOR_N_RESIZE;
            case CREACT_CURSOR_E_RESIZE: return SDL_SYSTEM_CURSOR_E_RESIZE;
            case CREACT_CURSOR_S_RESIZE: return SDL_SYSTEM_CURSOR_S_RESIZE;
            case CREACT_CURSOR_W_RESIZE: return SDL_SYSTEM_CURSOR_W_RESIZE;
            case CREACT_CURSOR_NE_RESIZE: return SDL_SYSTEM_CURSOR_NE_RESIZE;
            case CREACT_CURSOR_NW_RESIZE: return SDL_SYSTEM_CURSOR_NW_RESIZE;
            case CREACT_CURSOR_SE_RESIZE: return SDL_SYSTEM_CURSOR_SE_RESIZE;
            case CREACT_CURSOR_SW_RESIZE: return SDL_SYSTEM_CURSOR_SW_RESIZE;
            case CREACT_CURSOR_DEFAULT:
            case CREACT_CURSOR_NONE: return SDL_SYSTEM_CURSOR_DEFAULT;
        }

        return SDL_SYSTEM_CURSOR_DEFAULT;
    }

    constexpr int32_t kCursorShapeCount = CREACT_CURSOR_NONE + 1;

    class SystemCursors {
    public:
        void show(int32_t shape) {
            if (shown_ == shape) return;

            if (shape == CREACT_CURSOR_NONE) SDL_HideCursor();
            else showSystemCursor(shape);

            shown_ = shape;
        }

        void release() {
            for (SDL_Cursor *&cursor: cache_) {
                if (!cursor) continue;

                SDL_DestroyCursor(cursor);
                cursor = nullptr;
            }

            shown_.reset();
        }

    private:
        void showSystemCursor(int32_t shape) {
            if (shown_ == CREACT_CURSOR_NONE) SDL_ShowCursor();

            if (SDL_Cursor *cursor = cached(shape)) SDL_SetCursor(cursor);
        }

        SDL_Cursor *cached(int32_t shape) {
            if (!cache_[shape]) cache_[shape] = SDL_CreateSystemCursor(sdlCursorFor(static_cast<creact_cursor>(shape)));

            return cache_[shape];
        }

        std::array<SDL_Cursor *, kCursorShapeCount> cache_{};
        std::optional<int32_t> shown_;
    };

    SystemCursors systemCursors;

    int32_t knownShapeOr(int32_t shape, int32_t fallback) {
        return shape >= 0 && shape < kCursorShapeCount ? shape : fallback;
    }
}

extern "C" {
void creact_sdl_set_cursor(int32_t shape) {
    systemCursors.show(knownShapeOr(shape, CREACT_CURSOR_DEFAULT));
}

void creact_sdl_release_cursors(void) {
    systemCursors.release();
}
}
