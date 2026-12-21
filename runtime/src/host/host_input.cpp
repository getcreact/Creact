#include "host/host_input.h"

#include "core/math.h"
#include "engine/js_runtime.h"
#include "text_edit/text_editor.h"

#include <utility>

namespace creact {
    namespace {
        std::function<int()> roleResolver(const std::function<int32_t(creact_button_role)> *resolve,
                                          creact_button_role role) {
            if (!*resolve) return {};

            return [resolve, role] { return int((*resolve)(role)); };
        }

        text_edit::Keymap editingKeymap(creact_keymap keymap) {
            return keymap == CREACT_KEYMAP_MAC ? text_edit::Keymap::Mac : text_edit::Keymap::Standard;
        }

    }

    HostInput::HostInput(const Host::CreateInfo &info, const HostSurface &surface) : info_(info), surface_(surface) {
    }

    void HostInput::create(JSRuntime *js) {
        router_ = std::make_unique<InputRouter>(js);
        router_->setButtonResolvers(roleResolver(&info_.resolveButton, CREACT_BUTTON_ROLE_CONFIRM),
                                    roleResolver(&info_.resolveButton, CREACT_BUTTON_ROLE_CANCEL),
                                    roleResolver(&info_.resolveButton, CREACT_BUTTON_ROLE_ACTION));
        router_->setCursorSink(cursorSink_);
        router_->setTextInputSink(textInputAdapter());
        router_->setClipboard(clipboard_);
        router_->setPrimarySelection(primarySelection_);
        router_->setConventions(&info_.conventions);
        router_->setInitialWindowState(info_.windowFocused, info_.windowHidden);
        applyConventions();
    }

    void HostInput::applyConventions() {
        if (router_) router_->setKeymap(editingKeymap(info_.conventions.keymap));
    }

    void HostInput::setClipboard(ClipboardSink sink) {
        clipboard_ = std::move(sink);
        if (router_) router_->setClipboard(clipboard_);
    }

    void HostInput::setPrimarySelection(ClipboardSink sink) {
        primarySelection_ = std::move(sink);
        if (router_) router_->setPrimarySelection(primarySelection_);
    }

    void HostInput::setCursorSink(std::function<void(creact_cursor)> sink) {
        cursorSink_ = std::move(sink);
        if (router_) router_->setCursorSink(cursorSink_);
    }

    void HostInput::setTextInputSink(std::function<void(bool, float, float, float, float, float)> sink) {
        textInputSink_ = std::move(sink);
        if (router_) router_->setTextInputSink(textInputAdapter());
    }

    std::function<void(const TextInputArea &)> HostInput::textInputAdapter() {
        return [this](const TextInputArea &a) { publishTextInput(a); };
    }

    HostInput::Scale HostInput::textInputScale() const {
        const float ds = positiveOrOne(info_.deviceScale);
        const float x = surface_.swapchainW > 0 && info_.logicalWidth > 0
                            ? float(surface_.swapchainW) / float(info_.logicalWidth)
                            : ds;
        const float y = surface_.swapchainH > 0 && info_.logicalHeight > 0
                            ? float(surface_.swapchainH) / float(info_.logicalHeight)
                            : ds;

        return {x, y};
    }

    void HostInput::emitTextInput(const TextInputArea &a) {
        if (!textInputSink_) return;

        textInputScale_ = textInputScale();
        const auto [sx, sy] = textInputScale_;
        textInputSink_(a.active, a.x * sx, a.y * sy, a.w * sx, a.h * sy, a.caret * sx);
    }

    void HostInput::publishTextInput(const TextInputArea &a) {
        textInputArea_ = a;
        emitTextInput(a);
    }

    void HostInput::refreshTextInputScale() {
        if (!textInputArea_.active || !textInputSink_) return;

        if (textInputScale() == textInputScale_) return;

        emitTextInput(textInputArea_);
    }
}
