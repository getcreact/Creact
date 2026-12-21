#include "render/layout_spec.h"

#include "render/side_storage.h"

namespace creact {
    InsetSpec &LayoutSpec::editInsets() {
        return ensureSide(insets_);
    }

    AutoMinState &LayoutSpec::editAutoMin() {
        return ensureSide(autoMin_);
    }

    size_t LayoutSpec::sideBytes() const {
        return sideSize(insets_) + sideSize(autoMin_);
    }
}
