#include <doctest/doctest.h>

#include "creact/creact.h"
#include "creact/creact_event.h"

#include <cstddef>

extern "C" {
size_t c_sizeof_bridge_router(void);
size_t c_sizeof_asset_source(void);
size_t c_sizeof_text_input_hints(void);
size_t c_sizeof_http_request(void);
size_t c_sizeof_http_response(void);
size_t c_sizeof_websocket_events(void);
size_t c_sizeof_websocket_sink(void);
size_t c_sizeof_platform_conventions(void);
size_t c_sizeof_host_create_info(void);
size_t c_sizeof_event(void);
}

namespace creact::test {
    TEST_CASE("c header: the public headers compile as C and give every struct the size C++ sees") {
        CHECK(c_sizeof_bridge_router() == sizeof(creact_bridge_router));
        CHECK(c_sizeof_asset_source() == sizeof(creact_asset_source));
        CHECK(c_sizeof_text_input_hints() == sizeof(creact_text_input_hints));
        CHECK(c_sizeof_http_request() == sizeof(creact_http_request));
        CHECK(c_sizeof_http_response() == sizeof(creact_http_response));
        CHECK(c_sizeof_websocket_events() == sizeof(creact_websocket_events));
        CHECK(c_sizeof_websocket_sink() == sizeof(creact_websocket_sink));
        CHECK(c_sizeof_platform_conventions() == sizeof(creact_platform_conventions));
        CHECK(c_sizeof_host_create_info() == sizeof(creact_host_create_info));
        CHECK(c_sizeof_event() == sizeof(creact_event));
    }
}
