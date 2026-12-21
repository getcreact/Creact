#ifndef CREACT_HOST_C_WEB_ADAPTERS_H
#define CREACT_HOST_C_WEB_ADAPTERS_H

#include "creact/creact.hpp"

#include "host/host_web_platform.h"
#include "input/router.h"

namespace creact {
    ClipboardSink cClipboardSink(creact_clipboard_write_fn write, creact_clipboard_read_fn read, void *user);

    HttpSink cHttpSink(creact_http_fn fn, creact_http_cancel_fn cancel, void *user);

    WebSocketSink cWebSocketSink(const creact_websocket_sink &sink);
}

#endif
