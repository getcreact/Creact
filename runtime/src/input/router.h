#ifndef CREACT_INPUT_ROUTER_H
#define CREACT_INPUT_ROUTER_H

#include "render/primitive_node.h"
#include "text_edit/input_hints.h"

#include "creact/creact.hpp"
#include "creact/creact_event.h"

#include <functional>
#include <memory>

namespace creact {
    class JSRuntime;
    struct EventRouter;

    namespace text_edit {
        enum class Keymap : uint8_t;
    }

    struct TextInputArea {
        bool active = false;
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;
        float caret = 0.0f;
        text_edit::InputHints hints;

        bool operator==(const TextInputArea &) const = default;
    };

    using ClipboardReadDone = std::function<void(const char *utf8, bool ok)>;

    struct ClipboardSink {
        std::function<bool(const char *utf8)> write;
        std::function<void(ClipboardReadDone done)> read;
    };

    class InputRouter {
    public:
        explicit InputRouter(JSRuntime *runtime);

        ~InputRouter();

        void setButtonResolvers(std::function<int()> resolveConfirm, std::function<int()> resolveCancel,
                                std::function<int()> resolveAction = nullptr);

        InputRouter(const InputRouter &) = delete;

        InputRouter &operator=(const InputRouter &) = delete;

        void setCursorSink(std::function<void(creact_cursor)> sink);

        void setTextInputSink(std::function<void(const TextInputArea &)> sink);

        void setClipboard(ClipboardSink sink);

        void setPrimarySelection(ClipboardSink sink);

        bool revealFocusedFieldAbove(float visibleBottom);

        void setTreeRoot(PrimitiveNode *root);

        void onNodeDestroyed(PrimitiveNode *node);

        void onNodeCreated(const PrimitiveNode *node);

        void invalidateHover();

        void invalidateGeometry();

        bool setPointerCapture(PrimitiveNode *node, uint32_t pointerId, bool capture);

        void setFocus(PrimitiveNode *node);

        bool handleEvent(const creact_event &ev, int logicalW, int logicalH, int physicalW = 0, int physicalH = 0);

        void tick(float dt, float logicalW, float logicalH);

        bool takeVisualDirty();

        static bool reportsVisualChange(creact_event_type type);

        void setConventions(const PlatformConventions *conventions);

        void setInitialWindowState(bool focused, bool hidden);

        void setKeymap(text_edit::Keymap keymap);

        bool cursorVisible() const;

        float cursorX() const;

        float cursorY() const;

        bool cursorHovered() const;

        bool windowFocused() const;

        bool windowHidden() const;

    private:
        std::unique_ptr<EventRouter> router_;
    };
}

#endif
