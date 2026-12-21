#include "creact/creact.h"
#include "creact/creact_event.h"
#include "creact/creact_sdl.h"

size_t c_sizeof_bridge_router(void) {
    return sizeof(creact_bridge_router);
}

size_t c_sizeof_asset_source(void) {
    return sizeof(creact_asset_source);
}

size_t c_sizeof_text_input_hints(void) {
    return sizeof(creact_text_input_hints);
}

size_t c_sizeof_http_request(void) {
    return sizeof(creact_http_request);
}

size_t c_sizeof_http_response(void) {
    return sizeof(creact_http_response);
}

size_t c_sizeof_websocket_events(void) {
    return sizeof(creact_websocket_events);
}

size_t c_sizeof_websocket_sink(void) {
    return sizeof(creact_websocket_sink);
}

size_t c_sizeof_platform_conventions(void) {
    return sizeof(creact_platform_conventions);
}

size_t c_sizeof_host_create_info(void) {
    return sizeof(creact_host_create_info);
}

size_t c_sizeof_event(void) {
    return sizeof(creact_event);
}
