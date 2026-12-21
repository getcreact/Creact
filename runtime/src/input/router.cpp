#include "input/router.h"

#include "input/router/event_router.h"
#include "input/router/soft_keyboard_reveal.h"

#include <utility>

namespace creact {
    InputRouter::InputRouter(JSRuntime *runtime) : router_(std::make_unique<EventRouter>(runtime)) {
    }

    InputRouter::~InputRouter() = default;

    void InputRouter::setButtonResolvers(std::function<int()> resolveConfirm, std::function<int()> resolveCancel,
                                         std::function<int()> resolveAction) {
        router_->gamepad.setButtonResolvers(std::move(resolveConfirm), std::move(resolveCancel),
                                            std::move(resolveAction));
    }

    void InputRouter::setCursorSink(std::function<void(creact_cursor)> sink) {
        router_->cursor.setSink(std::move(sink));
    }

    void InputRouter::setTextInputSink(std::function<void(const TextInputArea &)> sink) {
        router_->focus.setTextInputSink(std::move(sink));
    }

    void InputRouter::setClipboard(ClipboardSink sink) {
        router_->editing.setClipboard(std::move(sink));
    }

    void InputRouter::setPrimarySelection(ClipboardSink sink) {
        router_->editing.setPrimarySelection(std::move(sink));
    }

    bool InputRouter::revealFocusedFieldAbove(float visibleBottom) {
        PrimitiveNode *focused = router_->focus.node();
        if (!router_->ctx.attached(focused) || !TextEditingRouter::edits(focused)) return false;

        if (!revealAboveSoftKeyboard(focused, visibleBottom)) return false;

        router_->ctx.visualDirty = true;
        router_->ctx.hoverDirty = true;

        return true;
    }

    void InputRouter::setConventions(const PlatformConventions *conventions) {
        router_->ctx.conventions = conventions;
    }

    void InputRouter::setInitialWindowState(bool focused, bool hidden) {
        router_->window.setInitialState(focused, hidden);
    }

    void InputRouter::setKeymap(text_edit::Keymap keymap) {
        router_->editing.setKeymap(keymap);
    }

    void InputRouter::setTreeRoot(PrimitiveNode *root) {
        if (router_->ctx.root == root) return;

        router_->ctx.root = root;
        router_->ctx.renewGeometry();
    }

    void InputRouter::onNodeDestroyed(PrimitiveNode *node) {
        if (node) router_->forget(node);
    }

    void InputRouter::onNodeCreated(const PrimitiveNode *node) {
        router_->ctx.noteCreated(node);
    }

    bool InputRouter::setPointerCapture(PrimitiveNode *node, uint32_t pointerId, bool capture) {
        if (!node) return false;

        if (capture) return router_->pointer.setCapture(node, pointerId);

        return router_->pointer.releaseCapture(node, pointerId);
    }

    void InputRouter::invalidateHover() {
        router_->ctx.hoverDirty = true;
    }

    void InputRouter::invalidateGeometry() {
        router_->ctx.renewGeometry();
        router_->ctx.hoverDirty = true;
    }

    void InputRouter::setFocus(PrimitiveNode *node) {
        DispatchScope scope(router_->ctx);
        router_->focus.set(node);
    }

    bool InputRouter::handleEvent(const creact_event &ev, int logicalW, int logicalH, int physicalW, int physicalH) {
        if (!router_->ctx.root) return false;

        DispatchScope scope(router_->ctx);

        return router_->route(ev, logicalPerPhysical(logicalW, logicalH, physicalW, physicalH));
    }

    void InputRouter::tick(float dt, float logicalW, float logicalH) {
        DispatchScope scope(router_->ctx);
        router_->tick(dt, logicalW, logicalH);
    }

    bool InputRouter::takeVisualDirty() {
        return std::exchange(router_->ctx.visualDirty, false);
    }

    bool InputRouter::reportsVisualChange(creact_event_type type) {
        return type == CREACT_EVENT_POINTER_MOVE || type == CREACT_EVENT_GAMEPAD_AXIS || type == CREACT_EVENT_SCROLL;
    }

    bool InputRouter::cursorVisible() const {
        return router_->ctx.cursor.visible;
    }

    float InputRouter::cursorX() const {
        return router_->ctx.cursor.x;
    }

    float InputRouter::cursorY() const {
        return router_->ctx.cursor.y;
    }

    bool InputRouter::cursorHovered() const {
        return router_->hover.leaf() != nullptr;
    }

    bool InputRouter::windowFocused() const {
        return router_->window.focused();
    }

    bool InputRouter::windowHidden() const {
        return router_->window.hidden();
    }
}
