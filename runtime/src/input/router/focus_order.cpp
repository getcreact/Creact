#include "input/router/focus_order.h"

#include "render/paint_queries.h"
#include "render/primitive_node.h"
#include "render/top_layer.h"
#include "text_edit/field_props.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace creact {
    namespace {
        int clampedToInt(double value) {
            constexpr double kLowest = std::numeric_limits<int>::min();
            constexpr double kHighest = std::numeric_limits<int>::max();

            return int(std::clamp(std::trunc(value), kLowest, kHighest));
        }

        std::optional<int> tabIndexOf(const PrimitiveNode *node) {
            const PropValue *v = node->props.find("tabIndex");
            if (!v) return std::nullopt;

            if (std::holds_alternative<double>(*v) && std::isfinite(std::get<double>(*v))) {
                return clampedToInt(std::get<double>(*v));
            }

            if (std::holds_alternative<std::string>(*v)) {
                const std::string &s = std::get<std::string>(*v);
                char *end = nullptr;
                const long long parsed = std::strtoll(s.c_str(), &end, 10);
                if (end != s.c_str() && *end == '\0') return clampedToInt(double(parsed));
            }

            return std::nullopt;
        }

        bool isLink(const PrimitiveNode *node) {
            const std::string *href = text_edit::stringProp(*node, "href");

            return href && !href->empty();
        }

        bool nativelyFocusable(const PrimitiveNode *node) {
            return node->type == PrimitiveType::TextInput || isButtonRole(node) || isLink(node);
        }

        bool isFocusable(const PrimitiveNode *node) {
            return node && !isDisabled(node) && (tabIndexOf(node) || nativelyFocusable(node));
        }

        bool hasArea(const PrimitiveNode *node) {
            return node->layout.w > 0.0f && node->layout.h > 0.0f;
        }

        bool overlaps(const PrimitiveNode::Layout &a, const PrimitiveNode::Layout &b) {
            return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
        }

        bool rendered(const PrimitiveNode *node) {
            if (!hasArea(node)) return false;

            bool scrollerBetween = false;
            for (const PrimitiveNode *c = node, *n = node->parent; n && !inTopLayer(*c); c = n, n = n->parent) {
                if ((n->overflow == OverflowMode::Hidden || n->overflow == OverflowMode::Clip) && !scrollerBetween &&
                    !overlaps(node->layout, n->layout)) {
                    return false;
                }

                if (n->overflow == OverflowMode::Scroll) scrollerBetween = true;
            }

            return true;
        }

        std::optional<int> tabStop(const PrimitiveNode *node) {
            if (isDisabled(node)) return std::nullopt;

            const std::optional<int> tabIndex = tabIndexOf(node);
            const bool focusable = tabIndex ? *tabIndex >= 0 : nativelyFocusable(node);
            if (!focusable || !rendered(node) || visibilityHidden(*node)) return std::nullopt;

            return std::max(tabIndex.value_or(0), 0);
        }

        struct Entry {
            PrimitiveNode *node;
            int tabIndex;
            size_t docIndex;
        };

        void collect(PrimitiveNode *node, std::vector<Entry> &out, size_t &docIndex, const PrimitiveNode *current,
                     size_t *currentDocIndex) {
            if (!node) return;

            const size_t index = docIndex++;
            if (node == current && currentDocIndex) *currentDocIndex = index;

            if (const std::optional<int> tabIndex = tabStop(node)) out.push_back({node, *tabIndex, index});

            for (PrimitiveNode *child: node->children) collect(child, out, docIndex, current, currentDocIndex);
        }

        std::vector<Entry> orderedEntries(PrimitiveNode *root, const PrimitiveNode *current, size_t *currentDocIndex) {
            std::vector<Entry> entries;
            size_t docIndex = 0;
            collect(root, entries, docIndex, current, currentDocIndex);
            std::stable_sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
                const bool aPositive = a.tabIndex > 0;
                const bool bPositive = b.tabIndex > 0;
                if (aPositive != bPositive) return aPositive;

                return aPositive && a.tabIndex < b.tabIndex;
            });

            return entries;
        }

        PrimitiveNode *neighbourAfterDocIndex(std::span<const Entry> entries, size_t docIndex, bool backward) {
            if (backward) {
                for (auto it = entries.rbegin(); it != entries.rend(); ++it) {
                    if (it->tabIndex == 0 && it->docIndex < docIndex) return it->node;
                }

                return entries.back().node;
            }

            for (const Entry &e: entries) {
                if (e.tabIndex == 0 && e.docIndex > docIndex) return e.node;
            }

            return entries.front().node;
        }
    }

    bool isButtonRole(const PrimitiveNode *node) {
        return text_edit::propIs(*node, "role", "button");
    }

    bool isDisabled(const PrimitiveNode *node) {
        return text_edit::boolProp(*node, "disabled");
    }

    bool isDisabledInChain(const PrimitiveNode *node) {
        for (const PrimitiveNode *n = node; n; n = n->parent) {
            if (isDisabled(n)) return true;
        }

        return false;
    }

    PrimitiveNode *focusTargetFor(PrimitiveNode *hit) {
        for (PrimitiveNode *n = hit; n; n = n->parent) {
            if (isFocusable(n)) return n;
        }

        return nullptr;
    }

    bool isActivatable(const PrimitiveNode *node) {
        return node && (isButtonRole(node) || isLink(node)) && !isDisabledInChain(node);
    }

    PrimitiveNode *nextInTabOrder(PrimitiveNode *root, const PrimitiveNode *current, bool backward) {
        constexpr size_t kNotInTree = std::numeric_limits<size_t>::max();
        size_t currentDocIndex = kNotInTree;
        std::vector<Entry> entries = orderedEntries(root, current, &currentDocIndex);
        const FocusScope scope = focusScopeOf(root);
        entries.erase(std::remove_if(entries.begin(), entries.end(),
                                     [&scope](const Entry &e) { return !scope.contains(e.node); }),
                      entries.end());
        if (entries.empty()) return nullptr;

        const auto at = std::find_if(entries.begin(), entries.end(),
                                     [current](const Entry &e) { return e.node == current; });
        if (at != entries.end()) {
            const size_t i = size_t(at - entries.begin());
            const size_t n = entries.size();

            return entries[backward ? (i + n - 1) % n : (i + 1) % n].node;
        }

        if (currentDocIndex == kNotInTree) return backward ? entries.back().node : entries.front().node;

        return neighbourAfterDocIndex(entries, currentDocIndex, backward);
    }
}
