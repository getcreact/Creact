#include "text_edit/field_size.h"

#include "text_edit/field_layout.h"
#include "text_edit/field_props.h"

#include <algorithm>

namespace creact::text_edit {
    namespace {
        constexpr int kDefaultRows = 2;
        constexpr double kMaxCount = 100000.0;

        int countProp(const PrimitiveNode &node, const char *key) {
            const std::optional<double> d = numberProp(node, key);

            return d && *d >= 1.0 ? int(std::min(*d, kMaxCount)) : 0;
        }

        float naturalWidth(const PrimitiveNode &node, MeasureGlyphSource *glyphs, bool multiline, bool content) {
            const int cols = multiline ? countProp(node, "cols") : 0;
            if (cols > 0) return float(cols) * FieldLayout(node, glyphs, 0.0f).digitWidth();

            return content ? FieldLayout(node, glyphs, 0.0f).maxLineWidth() + kCaretRoom : 0.0f;
        }
    }

    int fieldRows(const PrimitiveNode &node) {
        const int rows = countProp(node, "rows");

        return rows > 0 ? rows : kDefaultRows;
    }

    std::optional<FieldSize> fieldIntrinsicSize(const PrimitiveNode &node, MeasureGlyphSource *glyphs, float width,
                                                bool widthExact) {
        const bool multiline = isMultiline(node);
        const bool content = propIs(node, "fieldSizing", "content");
        if (!multiline && !content) return std::nullopt;

        float w = std::max(0.0f, width);
        if (!widthExact) {
            w = naturalWidth(node, glyphs, multiline, content);
            if (width >= 0.0f) w = std::min(w, width);
        }

        const FieldLayout layout(node, glyphs, w);
        float lines = 1.0f;
        if (multiline) lines = content ? float(std::max<size_t>(1, layout.lineCount())) : float(fieldRows(node));

        return FieldSize{.width = w, .height = lines * layout.lineAdvance()};
    }
}
