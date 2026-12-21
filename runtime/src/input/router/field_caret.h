#ifndef CREACT_INPUT_ROUTER_FIELD_CARET_H
#define CREACT_INPUT_ROUTER_FIELD_CARET_H

#include "layout/text_metrics.h"
#include "render/primitive_node.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace creact {
    struct FieldCaret {
        float x = 0.0f;
        float top = 0.0f;
        float height = 0.0f;
    };

    class FieldCaretCache {
    public:
        FieldCaret of(const PrimitiveNode &field, MeasureGlyphSource *glyphs);

        void forget(const PrimitiveNode *field);

    private:
        struct Key {
            const PrimitiveNode *field = nullptr;
            MeasureGlyphSource *glyphs = nullptr;
            void *font = nullptr;
            uint32_t revision = 0;
            size_t valueSize = 0;
            float scrollX = 0.0f;
            float scrollY = 0.0f;
            float width = 0.0f;
            float height = 0.0f;
            float padL = 0.0f, padT = 0.0f, padR = 0.0f, padB = 0.0f;
            std::string fontFamily;
            float fontSize = 0.0f;
            int fontWeight = 0;
            FontSlant fontStyle = FontSlant::Normal;
            LineHeightUnit lineHeightUnit = LineHeightUnit::Normal;
            float lineHeightValue = 0.0f;
            float letterSpacing = 0.0f;
            TextAlign textAlign = TextAlign::Start;
            bool uppercase = false;
            bool multiline = false;
            bool secure = false;
            bool wraps = false;

            bool operator==(const Key &) const = default;
        };

        static Key keyOf(const PrimitiveNode &field, MeasureGlyphSource *glyphs);

        static FieldCaret measure(const PrimitiveNode &field, MeasureGlyphSource *glyphs);

        std::optional<Key> key_;
        FieldCaret caret_;
    };
}

#endif
