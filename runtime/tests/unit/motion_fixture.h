#ifndef CREACT_TESTS_UNIT_MOTION_FIXTURE_H
#define CREACT_TESTS_UNIT_MOTION_FIXTURE_H

#include "layout_fixture.h"
#include "render/style/animator.h"

#include <cmath>
#include <string>
#include <vector>

namespace creact::test {
    struct MotionClock {
        static inline double now = 0.0;

        static double read() { return now; }

        MotionClock() {
            now = 0.0;
            creact::setNowMsOverrideForTesting(&MotionClock::read);
        }

        ~MotionClock() { creact::setNowMsOverrideForTesting(nullptr); }

        MotionClock(const MotionClock &) = delete;

        MotionClock &operator=(const MotionClock &) = delete;
    };

    struct MotionTree : MotionClock, LayoutTree {
        MotionTree() : LayoutTree(1) {}

        void at(double ms) { now = ms; }

        void tick(double ms) {
            now = ms;
            layout.tickAnimations(ms);
        }

        std::vector<std::string> events() {
            std::vector<std::string> out;
            for (const creact::MotionDispatch &d: layout.takeMotionEvents()) out.push_back(summarize(d.json));

            return out;
        }

        static std::string field(const std::string &json, const char *key) {
            const std::string needle = std::string("\"") + key + "\":";
            const size_t at = json.find(needle);
            if (at == std::string::npos) return {};

            const size_t begin = at + needle.size();
            if (json[begin] == '"') {
                const size_t end = json.find('"', begin + 1);

                return json.substr(begin + 1, end - begin - 1);
            }

            size_t end = begin;
            while (end < json.size() && json[end] != ',' && json[end] != '}') ++end;

            return json.substr(begin, end - begin);
        }

        static std::string summarize(const std::string &json) {
            std::string name = field(json, "propertyName");
            if (name.empty()) name = field(json, "animationName");
            const double elapsed = std::stod(field(json, "elapsedTime"));

            return field(json, "type") + ":" + name + "@" + std::to_string(std::llround(elapsed * 1000.0));
        }
    };

    inline const creact::TransitionEntry *transitionOf(const creact::PrimitiveNode *n, creact::AnimatableProp prop) {
        if (!n->animator) return nullptr;

        for (const auto &tr: n->animator->transitions) {
            if (tr.prop == prop) return &tr;
        }

        return nullptr;
    }
}

#endif
