#include "render/style/animation/animation_spec.h"

#include "render/style/animation/animation_keywords.h"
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
        constexpr std::string_view kWarningPrefix = "animation:";

        struct ShorthandSlots {
            int times = 0;
            bool easing = false;
            bool iterations = false;
            bool direction = false;
            bool fill = false;
            bool playState = false;
        };

        template<class T>
        bool claim(bool &taken, const std::optional<T> &value, T &field) {
            if (taken || !value) return false;

            taken = true;
            field = *value;

            return true;
        }

        bool claimEasing(std::string_view t, ShorthandSlots &slots, AnimationSpec &spec) {
            if (slots.easing || !looksLikeEasing(t)) return false;

            slots.easing = true;
            spec.easing = easingOrEase(t, kWarningPrefix);

            return true;
        }

        bool claimIterations(std::string_view t, ShorthandSlots &slots, AnimationSpec &spec) {
            if (slots.iterations) return false;

            const std::optional<IterationCount> count = parseIterationCount(t);
            if (!count) return false;

            slots.iterations = true;
            applyIterationCount(spec, *count);

            return true;
        }

        bool claimDirection(std::string_view t, ShorthandSlots &slots, AnimationSpec &spec) {
            return claim(slots.direction, parsePlaybackDirection(t), spec.direction);
        }

        bool claimFill(std::string_view t, ShorthandSlots &slots, AnimationSpec &spec) {
            return !cssIEquals(t, "none") && claim(slots.fill, parseFillMode(t), spec.fillMode);
        }

        bool claimPlayState(std::string_view t, ShorthandSlots &slots, AnimationSpec &spec) {
            return claim(slots.playState, parsePaused(t), spec.paused);
        }

        bool claimKeyword(std::string_view t, ShorthandSlots &slots, AnimationSpec &spec) {
            return claimEasing(t, slots, spec) || claimIterations(t, slots, spec) || claimDirection(t, slots, spec) ||
                   claimFill(t, slots, spec) || claimPlayState(t, slots, spec);
        }

        void applyToken(std::string_view t, ShorthandSlots &slots, AnimationSpec &spec) {
            if (isTimeToken(t)) {
                assignTime(spec, slots.times++, parseTime(t));

                return;
            }

            if (!claimKeyword(t, slots, spec) && spec.name.empty()) spec.name = std::string(t);
        }

        AnimationSpec parseEntry(std::string_view entry) {
            AnimationSpec spec;
            CssScanner sc(entry);
            ShorthandSlots slots;
            CssToken t;
            while (sc.nextToken(&t)) applyToken({t.begin, t.size()}, slots, spec);

            return spec;
        }

        std::vector<AnimationSpec> shorthandEntries(std::string_view shorthand) {
            std::vector<AnimationSpec> entries;
            for (const std::string &entry: splitCssList(shorthand)) {
                AnimationSpec spec = parseEntry(entry);
                if (spec.name.empty()) spec.name = "none";
                entries.push_back(std::move(spec));
            }

            return entries;
        }

        std::vector<std::string> entryNames(std::span<const AnimationSpec> base, std::string_view nameList) {
            if (!nameList.empty()) return splitCssList(nameList);

            std::vector<std::string> names;
            for (const AnimationSpec &s: base) names.push_back(s.name);

            return names;
        }

        void setDuration(std::string_view v, AnimationSpec &s) {
            s.durationMs = std::max(parseTime(v), 0.0);
        }

        void setDelay(std::string_view v, AnimationSpec &s) {
            s.delayMs = parseTime(v);
        }

        void setEasing(std::string_view v, AnimationSpec &s) {
            s.easing = easingOrEase(v, kWarningPrefix);
        }

        void setIterations(std::string_view v, AnimationSpec &s) {
            if (const std::optional<IterationCount> count = parseIterationCount(v)) applyIterationCount(s, *count);
        }

        void setDirection(std::string_view v, AnimationSpec &s) {
            s.direction = parsePlaybackDirection(v).value_or(s.direction);
        }

        void setFillMode(std::string_view v, AnimationSpec &s) {
            s.fillMode = parseFillMode(v).value_or(s.fillMode);
        }

        void setPlayState(std::string_view v, AnimationSpec &s) {
            s.paused = parsePaused(v).value_or(s.paused);
        }

        using LonghandApply = void (*)(std::string_view, AnimationSpec &);

        struct Longhand {
            std::vector<std::string> items;
            LonghandApply apply;
        };

        void applyLonghand(const Longhand &longhand, size_t i, AnimationSpec &spec) {
            if (!longhand.items.empty()) longhand.apply(longhand.items[i % longhand.items.size()], spec);
        }
    }

    bool AnimationSpec::isNone() const {
        return name.empty() || cssIEquals(name, "none");
    }

    std::optional<AnimationSpec> parseAnimationSpec(std::string_view s) {
        AnimationSpec spec = parseEntry(s);
        if (spec.isNone()) return std::nullopt;

        return spec;
    }

    std::vector<AnimationSpec> composeAnimationSpecs(std::string_view shorthand, const AnimationLonghands &l) {
        const std::vector<AnimationSpec> base = shorthandEntries(shorthand);
        const std::vector<std::string> names = entryNames(base, l.name);
        const Longhand longhands[] = {
            {splitCssList(l.duration), setDuration},     {splitCssList(l.delay), setDelay},
            {splitCssList(l.timingFunction), setEasing}, {splitCssList(l.iterationCount), setIterations},
            {splitCssList(l.direction), setDirection},   {splitCssList(l.fillMode), setFillMode},
            {splitCssList(l.playState), setPlayState},
        };

        std::vector<AnimationSpec> out;
        out.reserve(names.size());
        for (size_t i = 0; i < names.size(); ++i) {
            AnimationSpec s = base.empty() ? AnimationSpec{} : base[i % base.size()];
            s.name = names[i];
            for (const Longhand &h: longhands) applyLonghand(h, i, s);

            out.push_back(std::move(s));
        }

        return out;
    }
}
