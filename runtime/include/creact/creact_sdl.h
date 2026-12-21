#ifndef CREACT_CREACT_SDL_H
#define CREACT_CREACT_SDL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "creact/creact_event.h"
#include "creact/export.h"

union SDL_Event;

#ifdef __cplusplus
extern "C" {
#endif

CREACT_API bool creact_event_from_sdl(const union SDL_Event *ev, float pointer_scale, creact_event *out);

CREACT_API size_t creact_events_from_sdl(const union SDL_Event *ev, float pointer_scale, creact_event *out,
                                         size_t capacity);

CREACT_API void creact_sdl_set_cursor(int32_t shape);

CREACT_API void creact_sdl_release_cursors(void);

CREACT_API void creact_log_use_sdl_sink(void);

#ifdef __cplusplus
}
#endif

#endif
