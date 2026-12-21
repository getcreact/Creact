#include "render/style/animation/transition_spec.h"

#include "diagnostics/log.h"
#include "render/style/animation/css_list.h"
#include "render/style/animation/css_time.h"
#include "render/style/animation/easing_parser.h"
#include "render/style/css_scan.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        constexpr const char *kWarningPrefix = "transition:";

        void warnCannotAnimate(const std::string &name) {
            diag::warnOnce(kWarningPrefix + name,
                           "creact: transition-property '%s' can't be animated (yet); that entry is ignored "
                           "(animatable: opacity, transform, translate, rotate, scale, transform-origin, colors, "
                           "shadows, border widths/radii, sizes, insets, margins, paddings, gaps, flex)",
                           name.c_str());
        }

        Easing transitionEasing(std::string_view text) {
            return easingOrEase(text, kWarningPrefix);
        }

        void setProperty(const std::string &name, TransitionSpec &spec) {
            spec.name = name;
            spec.props.reset();
            spec.all = cssIEquals(name, "all");
            spec.none = cssIEquals(name, "none");
            if (spec.all || spec.none) return;

            spec.props = resolveTransitionProperty(name);
            if (spec.props.none()) warnCannotAnimate(name);
        }

        bool isBehaviorKeyword(std::string_view t) {
            return cssIEquals(t, "normal") || cssIEquals(t, "allow-discrete");
        }

        void applyToken(std::string_view t, int &timeIndex, TransitionSpec &spec) {
            if (isTimeToken(t)) assignTime(spec, timeIndex++, parseTime(t));
            else if (looksLikeEasing(t)) spec.easing = transitionEasing(t);
            else if (!isBehaviorKeyword(t)) setProperty(std::string(t), spec);
        }

        TransitionSpec parseEntry(std::string_view entry) {
            TransitionSpec spec;
            spec.name = "all";
            spec.all = true;
            CssScanner sc(entry);
            int timeIndex = 0;
            CssToken t;
            while (sc.nextToken(&t)) applyToken({t.begin, t.size()}, timeIndex, spec);

            return spec;
        }

        template<class T, class Parse>
        std::vector<T> parsedList(std::string_view text, Parse parse) {
            std::vector<T> out;
            for (const std::string &item: splitCssList(text)) out.push_back(parse(item));

            return out;
        }

        template<class T>
        const T &cycled(std::span<const T> items, size_t i) {
            return items[i % items.size()];
        }

        std::vector<std::string> entryNames(std::span<const TransitionSpec> base,
                                            const TransitionLonghands &longhands) {
            std::vector<std::string> names = splitCssList(longhands.property);
            if (longhands.property.empty()) {
                for (const TransitionSpec &s: base) names.push_back(s.name);
            }

            if (names.empty() && !longhands.duration.empty()) names.emplace_back("all");

            return names;
        }

        struct LonghandLists {
            std::vector<double> durations;
            std::vector<double> delays;
            std::vector<Easing> easings;
        };

        LonghandLists parseLonghandLists(const TransitionLonghands &longhands) {
            return {
                parsedList<double>(longhands.duration, parseTime), parsedList<double>(longhands.delay, parseTime),
                parsedList<Easing>(longhands.timingFunction, transitionEasing)
            };
        }

        void applyLonghands(TransitionSpec &spec, size_t i, const LonghandLists &lists) {
            if (!lists.durations.empty()) spec.durationMs = std::max(cycled<double>(lists.durations, i), 0.0);

            if (!lists.delays.empty()) spec.delayMs = cycled<double>(lists.delays, i);

            if (!lists.easings.empty()) spec.easing = cycled<Easing>(lists.easings, i);
        }
    }

    bool TransitionSpec::covers(AnimatableProp prop) const {
        if (none) return false;

        return all || props.test(animatablePropIndex(prop));
    }

    std::vector<TransitionSpec> composeTransitionSpecs(std::string_view shorthand,
                                                       const TransitionLonghands &longhands) {
        const std::vector<TransitionSpec> base = parseTransitionSpecs(shorthand);
        const std::vector<std::string> names = entryNames(base, longhands);
        const LonghandLists lists = parseLonghandLists(longhands);

        std::vector<TransitionSpec> out;
        out.reserve(names.size());
        for (size_t i = 0; i < names.size(); ++i) {
            TransitionSpec s = base.empty() ? TransitionSpec{} : cycled<TransitionSpec>(base, i);
            setProperty(names[i], s);
            applyLonghands(s, i, lists);
            out.push_back(std::move(s));
        }

        return out;
    }

    std::vector<TransitionSpec> parseTransitionSpecs(std::string_view s) {
        std::vector<TransitionSpec> specs;
        for (const std::string &entry: splitCssList(s)) {
            if (!entry.empty()) specs.push_back(parseEntry(entry));
        }

        return specs;
    }

    const TransitionSpec *findTransitionFor(std::span<const TransitionSpec> specs, AnimatableProp prop) {
        for (auto it = specs.rbegin(); it != specs.rend(); ++it) {
            if (it->covers(prop)) return &*it;
        }

        return nullptr;
    }

    AnimatablePropSet coveredProps(std::span<const TransitionSpec> specs) {
        AnimatablePropSet props;
        for (const TransitionSpec &spec: specs) {
            if (spec.none) continue;

            if (spec.all) return AnimatablePropSet().set();

            props |= spec.props;
        }

        return props;
    }

    void resetTransitionWarningsForTesting() {
        diag::resetWarnOnce(kWarningPrefix);
    }

    size_t transitionWarningCountForTesting() {
        return diag::warnOnceCount(kWarningPrefix);
    }
}
