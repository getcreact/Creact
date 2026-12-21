#include "render/style/paint_effects.h"

#include "diagnostics/log.h"
#include "render/style/css_parts.h"

#include <cmath>

namespace creact {
    void warnPaintValue(const char *key, const std::string &value) {
        diag::warnOnce(std::string("paint-value:") + key, "creact: %s: unsupported value \"%s\", ignored", key,
                       value.c_str());
    }

    std::optional<BorderStyle> parseBorderStyle(std::string_view value) {
        static constexpr CssKeyword<BorderStyle> kStyles[] = {
            {"none", BorderStyle::None},     {"hidden", BorderStyle::Hidden}, {"solid", BorderStyle::Solid},
            {"dashed", BorderStyle::Dashed}, {"dotted", BorderStyle::Dotted}, {"double", BorderStyle::Double},
            {"groove", BorderStyle::Groove}, {"ridge", BorderStyle::Ridge},   {"inset", BorderStyle::Inset},
            {"outset", BorderStyle::Outset},
        };

        return cssKeyword<BorderStyle>(value, kStyles);
    }

    FilterSpec FilterEffects::effectiveFilter() const {
        FilterSpec f = filter;
        if (blurKey > 0.0f) f.blur = std::sqrt(f.blur * f.blur + blurKey * blurKey);

        return f;
    }
}
