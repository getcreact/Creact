#include "render/backend/text/font_match.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace creact {
    namespace {
        struct Rank {
            int tier = 0;
            int distance = 0;

            auto operator<=>(const Rank &o) const = default;
        };

        constexpr std::array<FontSlant, 3> styleOrder(FontSlant slant) {
            switch (slant) {
                case FontSlant::Italic: return {FontSlant::Italic, FontSlant::Oblique, FontSlant::Normal};
                case FontSlant::Oblique: return {FontSlant::Oblique, FontSlant::Italic, FontSlant::Normal};
                default: return {FontSlant::Normal, FontSlant::Oblique, FontSlant::Italic};
            }
        }

        Rank weightRank(const FaceDescriptor &d, int desired) {
            const int w = std::clamp(desired, std::min(d.weightMin, d.weightMax), std::max(d.weightMin, d.weightMax));
            if (w == desired) return Rank{0, 0};

            if (desired >= 400 && desired <= 500) {
                if (w > desired && w <= 500) return Rank{1, w - desired};

                return w < desired ? Rank{2, desired - w} : Rank{3, w - desired};
            }

            const bool lighterFirst = desired < 400;
            if ((w < desired) == lighterFirst) return Rank{1, std::abs(w - desired)};

            return Rank{2, std::abs(w - desired)};
        }
    }

    size_t matchFontDescriptor(std::span<const FaceDescriptor> descriptors, int weight, FontSlant slant) {
        for (const FontSlant style: styleOrder(slant)) {
            size_t best = descriptors.size();
            Rank bestRank;
            for (size_t i = 0; i < descriptors.size(); ++i) {
                if (descriptors[i].style != style) continue;

                const Rank rank = weightRank(descriptors[i], weight);
                if (best == descriptors.size() || rank < bestRank) {
                    best = i;
                    bestRank = rank;
                }
            }

            if (best != descriptors.size()) return best;
        }

        return descriptors.size();
    }
}
