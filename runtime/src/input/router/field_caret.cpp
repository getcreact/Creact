#include "input/router/field_caret.h"

#include "render/text_style.h"
#include "text_edit/field_layout.h"

#include <algorithm>
#include <utility>

namespace creact {
    FieldCaret FieldCaretCache::of(const PrimitiveNode &field, MeasureGlyphSource *glyphs) {
        Key key = keyOf(field, glyphs);
        if (key_ == key) return caret_;

        caret_ = measure(field, glyphs);
        key_ = std::move(key);

        return caret_;
    }

    void FieldCaretCache::forget(const PrimitiveNode *field) {
        if (key_ && key_->field == field) key_.reset();
    }

    FieldCaretCache::Key FieldCaretCache::keyOf(const PrimitiveNode &field, MeasureGlyphSource *glyphs) {
        const PrimitiveNode::Paint &p = field.paint;
        const PrimitiveNode::Layout &box = field.layout;
        const TextEditState &edit = field.input().edit;
        const int weight = resolvedFontWeight(p);

        return Key{
            .field = &field,
            .glyphs = glyphs,
            .font = glyphs ? glyphs->findFontStyled(p.fontFamily, weight, p.text.fontStyle) : nullptr,
            .revision = edit.revision,
            .valueSize = p.textValue.size(),
            .scrollX = edit.scrollX,
            .scrollY = edit.scrollY,
            .width = box.w,
            .height = box.h,
            .padL = box.padL,
            .padT = box.padT,
            .padR = box.padR,
            .padB = box.padB,
            .fontFamily = p.fontFamily,
            .fontSize = resolvedFontSize(p),
            .fontWeight = weight,
            .fontStyle = p.text.fontStyle,
            .lineHeightUnit = p.lineHeightUnit,
            .lineHeightValue = p.lineHeightValue,
            .letterSpacing = p.letterSpacing,
            .textAlign = p.textAlign,
            .uppercase = p.text.isUppercase(),
            .multiline = text_edit::isMultiline(field),
            .secure = text_edit::isSecure(field),
            .wraps = text_edit::softWraps(field),
        };
    }

    FieldCaret FieldCaretCache::measure(const PrimitiveNode &field, MeasureGlyphSource *glyphs) {
        const text_edit::FieldLayout layout(field, glyphs);
        const TextEditState &edit = field.input().edit;
        FieldCaret caret{.x = layout.caretLocalX(edit), .top = 0.0f, .height = field.layout.h};
        if (layout.multiline()) {
            caret.top = std::max(0.0f, layout.lineTop(layout.caretLine(edit), edit.scrollY));
            caret.height = std::min(caret.height, layout.lineAdvance());
        }

        return caret;
    }
}
