#include "host/c_web_adapters.h"

#include "host/c_boundary.h"

#include <memory>
#include <utility>

namespace creact {
    namespace {
        void completeClipboardRead(void *request, const char *utf8, bool ok) {
            std::unique_ptr<ClipboardReadDone> done(static_cast<ClipboardReadDone *>(request));
            dropExceptions("a clipboard read completion", [&] {
                if (done && *done) (*done)(utf8, ok);
            });
        }
    }

    ClipboardSink cClipboardSink(creact_clipboard_write_fn write, creact_clipboard_read_fn read, void *user) {
        ClipboardSink sink;
        if (write) sink.write = [write, user](const char *utf8) { return write(user, utf8); };

        if (read) {
            sink.read = [read, user](ClipboardReadDone done) {
                read(user, &completeClipboardRead, std::make_unique<ClipboardReadDone>(std::move(done)).release());
            };
        }

        return sink;
    }
}
