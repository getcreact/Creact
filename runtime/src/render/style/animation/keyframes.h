#ifndef CREACT_RENDER_STYLE_ANIMATION_KEYFRAMES_H
#define CREACT_RENDER_STYLE_ANIMATION_KEYFRAMES_H

#include "core/string_hash.h"
#include "render/primitive_node.h"
#include "render/style/animation/easing.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace creact {
    struct KeyframeTracks;

    struct KeyframeStop {
        float offset = 0;
        std::vector<std::pair<std::string, PropValue>> props;
        std::optional<Easing> easing;
    };

    struct Keyframes {
        std::string name;
        std::vector<KeyframeStop> stops;
        mutable std::shared_ptr<KeyframeTracks> compiled;
    };

    using KeyframeMap = std::unordered_map<std::string, Keyframes, StringHash, std::equal_to<>>;

    class KeyframeTable {
    public:
        bool loadFromJSON(std::string_view json, std::string *error);

        const Keyframes *lookup(std::string_view name) const;

        void clear() { entries_.clear(); }

        size_t size() const { return entries_.size(); }

    private:
        KeyframeMap entries_;
    };
}

#endif
