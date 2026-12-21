#ifndef CREACT_RENDER_BACKEND_TEXT_PAIR_KERNING_H
#define CREACT_RENDER_BACKEND_TEXT_PAIR_KERNING_H

#include "render/backend/text/font_table_view.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace creact {
    class PairKerning {
    public:
        static PairKerning parse(std::span<const uint8_t> font, int faceIndex);

        int adjustment(int first, int second) const;

        bool empty() const { return lookups_.empty() && kernPairs_.bytes.empty(); }

    private:
        struct PairLookup {
            std::vector<FontTableView> subtables;
        };

        std::optional<int> positioningAdjustment(int first, int second) const;

        std::optional<int> kernTableAdjustment(int first, int second) const;

        std::vector<PairLookup> lookups_;
        FontTableView kernPairs_;
    };
}

#endif
