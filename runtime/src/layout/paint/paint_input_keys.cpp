#include "layout/paint/paint_handlers.h"

#include "layout/paint/paint_text_values.h"
#include "layout/paint/paint_values.h"
#include "render/style/css_number.h"
#include "text_edit/field_layout.h"

#include <optional>
#include <string>

namespace creact {
    namespace {
        bool flagOf(const PropValue &v) {
            if (const auto *b = std::get_if<bool>(&v)) return *b;

            if (const auto *s = std::get_if<std::string>(&v)) return *s != "false";

            return false;
        }
    }

    void applyTextValue(PrimitiveNode *node, const PropValue &v) {
        if (const auto *s = std::get_if<std::string>(&v)) text_edit::setValueFromApp(*node, *s);
        else if (isReset(v)) text_edit::setValueFromApp(*node, {});
        else return;

        if (!node->paint.text.spans.empty()) node->paint.text.spansDirty = true;
    }

    void applyPlaceholder(PrimitiveNode *node, const PropValue &v) {
        if (const auto *s = std::get_if<std::string>(&v)) node->editInput().placeholder = *s;
        else if (isReset(v) && node->hasInput()) node->editInput().placeholder.clear();
    }

    void applyCaretPos(PrimitiveNode *node, const PropValue &v) {
        if (const auto *d = std::get_if<double>(&v)) node->editInput().caretPos = clampToInt(*d);
        else if (isReset(v) && node->hasInput()) node->editInput().caretPos = 0;
    }

    void applyFocused(PrimitiveNode *node, const PropValue &v) {
        if (const auto *b = std::get_if<bool>(&v)) node->editInput().focused = *b;
        else if (isReset(v) && node->hasInput()) node->editInput().focused = false;
    }

    void applySecure(PrimitiveNode *node, const PropValue &v) {
        if (!isReset(v) || node->hasInput()) node->editInput().secure = flagOf(v);
    }

    void applyMultiline(PrimitiveNode *node, const PropValue &v) {
        if (!isReset(v) || node->hasInput()) node->editInput().multiline = flagOf(v);
    }

    void applyCaretColor(PrimitiveNode *node, const PropValue &v) {
        const bool automatic = isReset(v) || propIs(v, "auto") || propIs(v, "currentcolor");
        const auto color = automatic ? std::nullopt : reportedIfInvalid("caretColor", v, colorOf(v));
        TextParams &t = node->paint.text;
        t.caretColorSet = color.has_value();
        if (color) t.caretColor = *color;

        setTextBit(node, TextBits::CaretColor, !isReset(v) && (automatic || color.has_value()));
    }
}
