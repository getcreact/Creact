#ifndef CREACT_RENDER_BACKEND_TEXT_PAINT_WALK_GUARD_H
#define CREACT_RENDER_BACKEND_TEXT_PAINT_WALK_GUARD_H

#include <algorithm>
#include <vector>

namespace creact {
    class PaintWalkGuard {
    public:
        static constexpr int kMaxDepth = 24;
        static constexpr int kMaxVisits = 4096;

        bool enter(int depth) { return depth < kMaxDepth && visits_++ < kMaxVisits; }

        bool enterGlyph(int glyph) {
            if (std::ranges::find(glyphs_, glyph) != glyphs_.end()) return false;

            glyphs_.push_back(glyph);

            return true;
        }

        void leaveGlyph() { glyphs_.pop_back(); }

    private:
        std::vector<int> glyphs_;
        int visits_ = 0;
    };
}

#endif
