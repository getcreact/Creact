#ifndef CREACT_CREACT_H
#define CREACT_CREACT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "creact/creact_event.h"
#include "creact/export.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct creact_host creact_host;

typedef struct creact_module creact_module;

typedef void (*creact_dispatch_fn)(void *user, const char *json, size_t len);

typedef void (*creact_query_done_fn)(void *done_user, bool ok, const char *json, size_t len);

typedef void (*creact_query_fn)(void *user, const char *name, size_t name_len, const char *payload, size_t payload_len,
                                creact_query_done_fn done, void *done_user);

typedef struct creact_bridge_router {
    uint32_t struct_size;
    void *user;
    creact_dispatch_fn dispatch;
    creact_query_fn query;
} creact_bridge_router;

typedef void (*creact_asset_free_fn)(void *user, uint8_t *data, size_t len);

typedef bool (*creact_asset_read_fn)(void *user, const char *rel_path, uint8_t **out_data, size_t *out_len);

typedef bool (*creact_asset_exists_fn)(void *user, const char *rel_path);

typedef void (*creact_asset_list_cb)(void *list_user, const char *rel_path, size_t len);

typedef bool (*creact_asset_list_fn)(void *user, const char *rel_dir, creact_asset_list_cb emit, void *list_user);

typedef struct creact_asset_source {
    uint32_t struct_size;
    void *user;
    creact_asset_read_fn read;
    creact_asset_exists_fn exists;
    creact_asset_list_fn list;
    creact_asset_free_fn free_buffer;
} creact_asset_source;

typedef void *(*creact_resolve_native_texture_fn)(void *user, const char *asset_id);

typedef uintptr_t (*creact_resolve_gl_texture_fn)(void *user, const char *asset_id);

typedef void (*creact_cursor_fn)(void *user, int32_t shape);

typedef void (*creact_text_input_fn)(void *user, bool active, float x, float y, float w, float h, float caret_offset_x);

typedef enum creact_input_mode {
    CREACT_INPUT_MODE_TEXT = 0,
    CREACT_INPUT_MODE_NONE = 1,
    CREACT_INPUT_MODE_DECIMAL = 2,
    CREACT_INPUT_MODE_NUMERIC = 3,
    CREACT_INPUT_MODE_TEL = 4,
    CREACT_INPUT_MODE_SEARCH = 5,
    CREACT_INPUT_MODE_EMAIL = 6,
    CREACT_INPUT_MODE_URL = 7
} creact_input_mode;

typedef enum creact_enter_key_hint {
    CREACT_ENTER_KEY_DEFAULT = 0,
    CREACT_ENTER_KEY_ENTER = 1,
    CREACT_ENTER_KEY_DONE = 2,
    CREACT_ENTER_KEY_GO = 3,
    CREACT_ENTER_KEY_NEXT = 4,
    CREACT_ENTER_KEY_PREVIOUS = 5,
    CREACT_ENTER_KEY_SEARCH = 6,
    CREACT_ENTER_KEY_SEND = 7
} creact_enter_key_hint;

typedef enum creact_autocapitalize {
    CREACT_AUTOCAPITALIZE_NONE = 0,
    CREACT_AUTOCAPITALIZE_SENTENCES = 1,
    CREACT_AUTOCAPITALIZE_WORDS = 2,
    CREACT_AUTOCAPITALIZE_CHARACTERS = 3
} creact_autocapitalize;

typedef struct creact_text_input_hints {
    uint32_t struct_size;
    int32_t input_mode;
    int32_t enter_key_hint;
    int32_t autocapitalize;
    bool autocorrect;
    bool multiline;
    bool secure;
} creact_text_input_hints;

typedef bool (*creact_clipboard_write_fn)(void *user, const char *utf8);

typedef void (*creact_clipboard_done_fn)(void *request, const char *utf8, bool ok);

typedef void (*creact_clipboard_read_fn)(void *user, creact_clipboard_done_fn done, void *request);

typedef bool (*creact_open_url_fn)(void *user, const char *url);

typedef bool (*creact_random_fn)(void *user, uint8_t *out, size_t len);

typedef struct creact_http_header {
    const char *name;
    const char *value;
} creact_http_header;

typedef enum creact_http_redirect {
    CREACT_HTTP_REDIRECT_FOLLOW = 0,
    CREACT_HTTP_REDIRECT_ERROR = 1,
    CREACT_HTTP_REDIRECT_MANUAL = 2
} creact_http_redirect;

typedef struct creact_http_request {
    uint32_t struct_size;
    const char *method;
    const char *url;
    const creact_http_header *headers;
    size_t header_count;
    const uint8_t *body;
    size_t body_len;
    int32_t redirect;
    int32_t timeout_ms;
} creact_http_request;

typedef struct creact_http_response {
    uint32_t struct_size;
    int32_t status;
    const char *status_text;
    const char *url;
    const creact_http_header *headers;
    size_t header_count;
    const uint8_t *body;
    size_t body_len;
    bool redirected;
    const char *error;
} creact_http_response;

typedef void (*creact_http_done_fn)(void *request, const creact_http_response *response);

typedef void (*creact_http_fn)(void *user, const creact_http_request *req, creact_http_done_fn done, void *request);

typedef void (*creact_http_cancel_fn)(void *user, void *request);

typedef struct creact_websocket_events {
    uint32_t struct_size;

    void (*opened)(void *socket, const char *protocol, const char *extensions);

    void (*message)(void *socket, const uint8_t *data, size_t len, bool binary);

    void (*closed)(void *socket, int32_t code, const char *reason, bool was_clean);
} creact_websocket_events;

typedef struct creact_websocket_sink {
    uint32_t struct_size;
    void *user;

    bool (*connect)(void *user, void *socket, const char *url, const char *sec_websocket_protocol,
                    const creact_websocket_events *events);

    bool (*send)(void *user, void *socket, const uint8_t *data, size_t len, bool binary);

    void (*close)(void *user, void *socket, int32_t code, const char *reason);
} creact_websocket_sink;

typedef void (*creact_wake_fn)(void *user);

typedef bool (*creact_time_zone_offset_fn)(void *user, double utc_ms, int32_t *minutes_east);

typedef enum creact_button_role {
    CREACT_BUTTON_ROLE_CONFIRM = 0,
    CREACT_BUTTON_ROLE_CANCEL = 1,
    CREACT_BUTTON_ROLE_ACTION = 2
} creact_button_role;

typedef int32_t (*creact_resolve_button_fn)(void *user, int32_t role);

typedef enum creact_log_level {
    CREACT_LOG_LEVEL_DEBUG = 0,
    CREACT_LOG_LEVEL_INFO = 1,
    CREACT_LOG_LEVEL_WARN = 2,
    CREACT_LOG_LEVEL_ERROR = 3
} creact_log_level;

typedef void (*creact_log_fn)(void *user, int32_t level, const char *message);

typedef enum creact_render_backend {
    CREACT_RENDER_BACKEND_AUTO = 0,
    CREACT_RENDER_BACKEND_SDL3GPU = 1,
    CREACT_RENDER_BACKEND_OPENGL = 2,
    CREACT_RENDER_BACKEND_EXTERNAL = 3
} creact_render_backend;

typedef enum creact_color_scheme { CREACT_COLOR_SCHEME_LIGHT = 0, CREACT_COLOR_SCHEME_DARK = 1 } creact_color_scheme;

typedef enum creact_scroll_profile {
    CREACT_SCROLL_PROFILE_DEFAULT = 0,
    CREACT_SCROLL_PROFILE_WINDOWS = 1,
    CREACT_SCROLL_PROFILE_MACOS = 2,
    CREACT_SCROLL_PROFILE_GTK = 3,
    CREACT_SCROLL_PROFILE_ANDROID = 4,
    CREACT_SCROLL_PROFILE_IOS = 5
} creact_scroll_profile;

typedef enum creact_keymap {
    CREACT_KEYMAP_DEFAULT = 0,
    CREACT_KEYMAP_STANDARD = 1,
    CREACT_KEYMAP_MAC = 2
} creact_keymap;

typedef enum creact_pointer_kind {
    CREACT_POINTER_DEFAULT = 0,
    CREACT_POINTER_FINE = 1,
    CREACT_POINTER_COARSE = 2,
    CREACT_POINTER_NONE = 3
} creact_pointer_kind;

typedef enum creact_pointer_mask {
    CREACT_POINTER_MASK_FINE = 0x1,
    CREACT_POINTER_MASK_COARSE = 0x2
} creact_pointer_mask;

typedef enum creact_hover_kind {
    CREACT_HOVER_DEFAULT = 0,
    CREACT_HOVER_HOVER = 1,
    CREACT_HOVER_NONE = 2
} creact_hover_kind;

typedef enum creact_contrast {
    CREACT_CONTRAST_DEFAULT = 0,
    CREACT_CONTRAST_NO_PREFERENCE = 1,
    CREACT_CONTRAST_MORE = 2,
    CREACT_CONTRAST_LESS = 3,
    CREACT_CONTRAST_CUSTOM = 4
} creact_contrast;

typedef enum creact_scrollbar_style {
    CREACT_SCROLLBAR_DEFAULT = 0,
    CREACT_SCROLLBAR_CLASSIC = 1,
    CREACT_SCROLLBAR_OVERLAY = 2
} creact_scrollbar_style;

typedef enum creact_focus_ring {
    CREACT_FOCUS_RING_DEFAULT = 0,
    CREACT_FOCUS_RING_STANDARD = 1,
    CREACT_FOCUS_RING_MAC = 2
} creact_focus_ring;

typedef enum creact_key_repeat {
    CREACT_KEY_REPEAT_DEFAULT = 0,
    CREACT_KEY_REPEAT_ON = 1,
    CREACT_KEY_REPEAT_OFF = 2
} creact_key_repeat;

typedef struct creact_system_colors {
    uint32_t canvas_rgba;
    uint32_t canvas_text_rgba;
    uint32_t highlight_rgba;
    uint32_t highlight_text_rgba;
    uint32_t link_text_rgba;
    uint32_t gray_text_rgba;
    uint32_t button_face_rgba;
    uint32_t button_text_rgba;
} creact_system_colors;

typedef struct creact_platform_conventions {
    uint32_t struct_size;
    float wheel_lines_per_notch;
    float wheel_chars_per_notch;
    float wheel_line_px;
    bool precise_scrolling;
    int32_t double_click_ms;
    float double_click_distance_px;
    float drag_threshold_px;
    float touch_slop_px;
    int32_t long_press_ms;
    int32_t caret_blink_ms;
    int32_t caret_blink_timeout_ms;
    float caret_width_px;
    int32_t key_repeat_delay_ms;
    int32_t key_repeat_interval_ms;
    int32_t keymap;
    int32_t scroll_profile;
    int32_t scrollbar_style;
    int32_t primary_pointer;
    int32_t primary_hover;
    uint32_t any_pointer;
    int32_t any_hover;
    int32_t color_scheme;
    int32_t contrast;
    bool forced_colors;
    bool reduced_motion;
    bool reduced_transparency;
    float animation_scale;
    float text_scale;
    uint32_t accent_rgba;
    uint32_t accent_text_rgba;
    const char *platform;
    const char *font_sans;
    const char *font_serif;
    const char *font_mono;
    const char *font_emoji;
    const char *locale;
    const char *languages;
    const char *time_zone;
    const char *font_sans_file;
    const char *font_serif_file;
    const char *font_mono_file;
    const char *font_emoji_file;
    int32_t focus_ring;
    int32_t key_repeat;
    creact_system_colors system_colors;
} creact_platform_conventions;

typedef struct creact_host_create_info {
    uint32_t struct_size;
    int32_t backend;

    void *native_window;

    void *native_device;

    void *native_queue;

    int32_t logical_width;
    int32_t logical_height;
    float device_scale;

    const char *assets_root;
    const creact_asset_source *asset_source;
    const creact_bridge_router *router;

    creact_resolve_native_texture_fn resolve_native_texture;
    void *resolve_native_texture_user;

    creact_resolve_gl_texture_fn resolve_gl_texture;
    void *resolve_gl_texture_user;

    creact_resolve_button_fn resolve_button;
    void *resolve_button_user;

    bool enable_hot_reload;

    const char *bundle_cache_path;

    const char *bundle_bytecode_path;

    uint64_t js_memory_limit_bytes;

    const creact_platform_conventions *conventions;
    const char *storage_dir;
    bool window_unfocused;
    bool window_hidden;
    const creact_module *const *modules;
    size_t module_count;
    const creact_module *const *available_modules;
    size_t available_module_count;
    uint32_t native_device_flags;
} creact_host_create_info;

CREACT_API creact_host *creact_host_create(const creact_host_create_info *info);

CREACT_API const char *creact_module_name(const creact_module *module);

CREACT_API void creact_host_destroy(creact_host *host);

CREACT_API bool creact_host_ok(const creact_host *host);

CREACT_API const char *creact_host_last_error(const creact_host *host);

CREACT_API void creact_host_tick(creact_host *host, float dt);

CREACT_API void creact_host_render_frame(creact_host *host, int32_t framebuffer_w, int32_t framebuffer_h);

CREACT_API void creact_host_render_into(creact_host *host, void *command_buffer, void *color_target,
                                        int32_t framebuffer_w, int32_t framebuffer_h);

CREACT_API bool creact_host_handle_event(creact_host *host, const creact_event *event);

CREACT_API bool creact_host_needs_redraw(const creact_host *host);

CREACT_API void creact_host_request_redraw(creact_host *host);

CREACT_API float creact_host_next_deadline(const creact_host *host);

CREACT_API void creact_host_resize(creact_host *host, int32_t w, int32_t h, float scale);

CREACT_API void creact_host_set_safe_area(creact_host *host, float top, float right, float bottom, float left);

CREACT_API void creact_host_set_soft_keyboard_inset(creact_host *host, float bottom);

CREACT_API void creact_host_set_color_scheme(creact_host *host, int32_t scheme);

CREACT_API void creact_host_set_platform_conventions(creact_host *host, const creact_platform_conventions *conventions);

CREACT_API void creact_host_push_event(creact_host *host, const char *json, size_t len);

CREACT_API void creact_host_set_open(creact_host *host, bool open);

CREACT_API bool creact_host_is_open(const creact_host *host);

CREACT_API void creact_host_reload(creact_host *host);

CREACT_API uint32_t creact_host_reload_count(const creact_host *host);

CREACT_API void creact_host_surface_lost(creact_host *host);

CREACT_API bool creact_host_surface_restored(creact_host *host, void *native_window);

CREACT_API void creact_host_set_cursor_sink(creact_host *host, creact_cursor_fn fn, void *user);

CREACT_API void creact_host_set_text_input_sink(creact_host *host, creact_text_input_fn fn, void *user);

CREACT_API bool creact_host_get_text_input_hints(const creact_host *host, creact_text_input_hints *out);

CREACT_API void creact_host_set_clipboard(creact_host *host, creact_clipboard_write_fn write,
                                          creact_clipboard_read_fn read, void *user);

CREACT_API void creact_host_set_primary_selection(creact_host *host, creact_clipboard_write_fn write,
                                                  creact_clipboard_read_fn read, void *user);

CREACT_API void creact_host_set_open_url(creact_host *host, creact_open_url_fn fn, void *user);

CREACT_API void creact_host_set_random(creact_host *host, creact_random_fn fn, void *user);

CREACT_API void creact_host_set_http(creact_host *host, creact_http_fn fn, creact_http_cancel_fn cancel, void *user);

CREACT_API void creact_host_set_websocket(creact_host *host, const creact_websocket_sink *sink);

CREACT_API void creact_host_set_wake(creact_host *host, creact_wake_fn fn, void *user);

CREACT_API void creact_host_set_time_zone_offset(creact_host *host, creact_time_zone_offset_fn fn, void *user);

CREACT_API void creact_host_invalidate_texture(creact_host *host, const char *asset);

CREACT_API void creact_set_log_sink(creact_log_fn fn, void *user);

CREACT_API void creact_set_log_level(int32_t min_level);

CREACT_API void creact_report_timing(const char *label);

#ifdef __cplusplus
}
#endif

#endif
