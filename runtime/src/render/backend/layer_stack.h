#ifndef CREACT_RENDER_BACKEND_LAYER_STACK_H
#define CREACT_RENDER_BACKEND_LAYER_STACK_H

#include "render/backend/draw/draw_types.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace creact {
    template<class Target>
    class LayerStack {
    public:
        struct Layer {
            Target target{};
            ClipRect bounds;
        };

        explicit LayerStack(Target base) : base_(base) {}

        void reset(Target base) {
            base_ = base;
            open_.clear();
        }

        size_t depth() const { return open_.size(); }

        void push(Target target, const ClipRect &bounds) { open_.push_back(Layer{target, bounds}); }

        std::optional<Layer> pop() {
            if (open_.empty()) return std::nullopt;

            const Layer top = open_.back();
            open_.pop_back();

            return top;
        }

        Target current() const { return below(0); }

        Target below(size_t skip) const {
            for (auto it = open_.rbegin(); it != open_.rend(); ++it) {
                if (!it->target) continue;

                if (skip == 0) return it->target;

                --skip;
            }

            return base_;
        }

    private:
        Target base_;
        std::vector<Layer> open_;
    };
}

#endif
