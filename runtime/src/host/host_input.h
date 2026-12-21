#ifndef CREACT_HOST_HOST_INPUT_H
#define CREACT_HOST_HOST_INPUT_H

#include "creact/creact.hpp"
#include "creact/creact_event.h"
#if defined(CREACT_BACKEND_SDL3GPU)
#include "creact/creact_sdl.h"
#endif

#include "host/host_surface.h"
#include "input/router.h"

#include <functional>
#include <memory>

namespace creact {
    class JSRuntime;

    class HostInput {
    public:
        HostInput(const Host::CreateInfo &info, const HostSurface &surface);

        void create(JSRuntime *js);

        void reset() { router_.reset(); }

        void applyConventions();

        InputRouter *router() const { return router_.get(); }

        void setCursorSink(std::function<void(creact_cursor)> sink);

        void setTextInputSink(std::function<void(bool, float, float, float, float, float)> sink);

        void setClipboard(ClipboardSink sink);

        const ClipboardSink &clipboard() const { return clipboard_; }

        void setPrimarySelection(ClipboardSink sink);

        void invalidatePointerDensity() { pointerDensityValid_ = false; }

        void refreshTextInputScale();

        const TextInputArea &textInputArea() const { return textInputArea_; }

    private:
        std::function<void(const TextInputArea &)> textInputAdapter();

        struct Scale {
            float x = 0.0f;
            float y = 0.0f;

            bool operator==(const Scale &) const = default;
        };

        Scale textInputScale() const;

        void emitTextInput(const TextInputArea &a);

        void publishTextInput(const TextInputArea &a);

#if defined(CREACT_BACKEND_SDL3GPU)
        float pointerPixelDensity();

        float computePointerPixelDensity() const;

        void sdlTextInput(bool active, float x, float y, float w, float h, float caret);

        text_edit::InputHints sdlStartedHints_;

        static ClipboardSink sdlClipboard();

        static ClipboardSink sdlPrimarySelection();
#endif

        const Host::CreateInfo &info_;
        const HostSurface &surface_;
        std::unique_ptr<InputRouter> router_;
#if defined(CREACT_BACKEND_SDL3GPU)
        std::function<void(creact_cursor)> cursorSink_ = [](creact_cursor c) { creact_sdl_set_cursor(c); };
        std::function<void(bool, float, float, float, float, float)> textInputSink_ =
            [this](bool active, float x, float y, float w, float h, float caret) {
                sdlTextInput(active, x, y, w, h, caret);
            };
        ClipboardSink clipboard_ = sdlClipboard();
        ClipboardSink primarySelection_ = sdlPrimarySelection();
#else
        std::function<void(creact_cursor)> cursorSink_;
        std::function<void(bool, float, float, float, float, float)> textInputSink_;
        ClipboardSink clipboard_;
        ClipboardSink primarySelection_;
#endif
        TextInputArea textInputArea_;
        Scale textInputScale_;
        float pointerDensity_ = 1.0f;
        bool pointerDensityValid_ = false;
    };
}

#endif
