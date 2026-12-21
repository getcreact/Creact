#include "layout/props/cascade.h"

#include "layout/paint/paint_keys.h"
#include "layout/yoga/style_to_yoga.h"
#include "render/style/style_table.h"
#include "render/top_layer.h"

#include <string>
#include <vector>

namespace creact {
    namespace {
        struct ClassValue {
            const PropValue *value = nullptr;
            bool important = false;
        };

        const StyleRule *classRule(const StyleTable *styles, const std::string &name) {
            return styles ? styles->lookup(name.c_str(), StyleTable::State::Normal) : nullptr;
        }

        ClassValue classValue(const StyleTable *styles, const std::vector<std::string> &classNames,
                              const std::string &key) {
            ClassValue best;
            int bestRank = 0;
            for (const std::string &name: classNames) {
                const StyleRule *rule = classRule(styles, name);
                const PropValue *v = rule ? rule->find(key) : nullptr;
                if (!v) continue;

                const int rank = rule->rankOf(key);
                if (best.value && rank < bestRank) continue;

                best = {v, rule->isImportant(key)};
                bestRank = rank;
            }

            return best;
        }

        std::vector<std::string> keysOf(const StyleTable *styles, const std::vector<std::string> &classNames) {
            std::vector<std::string> keys;
            for (const std::string &name: classNames) {
                const StyleRule *rule = classRule(styles, name);
                if (!rule) continue;

                for (const auto &entry: rule->props.entries) keys.push_back(entry.first);
            }

            return keys;
        }

        void recordInline(PrimitiveNode *node, const std::string &key, const PropValue &v) {
            if (std::holds_alternative<std::monostate>(v)) node->props.erase(key);
            else node->props.set(key, v);
        }
    }

    const PropValue *cascadedValue(const PrimitiveNode *node, const StyleTable *styles, const std::string &key) {
        const ClassValue fromClass = classValue(styles, node->classNames, key);
        if (fromClass.important) return fromClass.value;

        if (const PropValue *v = node->props.find(key)) return v;

        return fromClass.value;
    }

    void applyKey(PrimitiveNode *node, const std::string &key, const PropValue &v) {
        if (key.empty()) return;

        if (key[0] == '_') {
            applyTopLayerKey(*node, key, v);

            return;
        }

        if (isPaintKey(key)) applyPaintKey(node, key, v);
        else applyStyleKey(node, key, v);
    }

    void applyCascadedKey(PrimitiveNode *node, const StyleTable *styles, const std::string &key) {
        const PropValue *v = cascadedValue(node, styles, key);
        applyKey(node, key, v ? *v : PropValue{});
    }

    void applyInlineDiff(PrimitiveNode *node, const StyleTable *styles, const PropMap &diff) {
        for (const auto &[key, v]: diff.entries) {
            recordInline(node, key, v);
            applyCascadedKey(node, styles, key);
        }
    }

    void applyClassNames(PrimitiveNode *node, const StyleTable *styles, const std::vector<std::string> &classNames) {
        const std::vector<std::string> previousKeys = keysOf(styles, node->classNames);
        node->classNames = classNames;
        for (const std::string &key: previousKeys) applyCascadedKey(node, styles, key);
        for (const std::string &key: keysOf(styles, classNames)) applyCascadedKey(node, styles, key);
    }
}
