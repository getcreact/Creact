#include "layout/animation/motion_events.h"
#include "motion_fixture.h"

#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("motion events: a border shorthand transition reports each longhand") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"borderRadius":0,"transition":"border-radius 100ms linear"})");
        t.props(box, R"({"borderRadius":10})");

        CHECK(t.events() == std::vector<std::string>{
                                "transitionrun:border-top-left-radius@0", "transitionrun:border-top-right-radius@0",
                                "transitionrun:border-bottom-right-radius@0",
                                "transitionrun:border-bottom-left-radius@0"
                            });
    }

    TEST_CASE("motion events: transition run, start and end come in order and start waits for the delay") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear 50ms"})");
        t.props(box, R"({"opacity":1})");
        CHECK(t.events() == std::vector<std::string>{"transitionrun:opacity@0"});

        t.tick(20.0);
        CHECK(t.events().empty());

        t.tick(60.0);
        CHECK(t.events() == std::vector<std::string>{"transitionstart:opacity@0"});

        t.tick(200.0);
        CHECK(t.events() == std::vector<std::string>{"transitionend:opacity@100"});
    }

    TEST_CASE("motion events: retargeting cancels the old transition before running the new one") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(40.0);
        t.events();

        t.props(box, R"({"opacity":0.5})");
        CHECK(t.events() == std::vector<std::string>{"transitioncancel:opacity@40", "transitionrun:opacity@0"});
    }

    TEST_CASE("motion events: the dispatch path is the target then its ancestors") {
        MotionTree t;
        auto *parent = t.add(t.root, R"({"width":10})");
        auto *box = t.add(parent, R"({"opacity":0,"transition":"opacity 10ms"})");
        t.props(box, R"({"opacity":1})");

        const auto dispatches = t.layout.takeMotionEvents();
        REQUIRE(dispatches.size() == 1);
        CHECK(dispatches[0].path == std::vector<uint32_t>{box->handle, parent->handle, t.root->handle});
        CHECK(dispatches[0].json ==
              R"({"type":"transitionrun","propertyName":"opacity","elapsedTime":0,"pseudoElement":"","seq":1})");
    }

    TEST_CASE("motion events: names are escaped, handle-less ancestors are skipped, a drain empties the queue") {
        PrimitiveNode root;
        PrimitiveNode middle;
        PrimitiveNode leaf;
        root.handle = 1;
        leaf.handle = 3;
        middle.parent = &root;
        leaf.parent = &middle;

        MotionEventQueue queue;
        queue.push({MotionEventType::AnimationIteration, &leaf, "a\"b\\c", 1.5});
        const std::vector<MotionDispatch> dispatches = queue.drain();

        REQUIRE(dispatches.size() == 1);
        CHECK(dispatches[0].path == std::vector<uint32_t>{3, 1});
        CHECK(
            dispatches[0].json ==
            R"({"type":"animationiteration","animationName":"a\"b\\c","elapsedTime":1.5,"pseudoElement":"","seq":1})");
        CHECK(queue.drain().empty());
    }

    TEST_CASE("motion events: identical events on a node and its ancestor carry different sequence numbers") {
        PrimitiveNode parent;
        PrimitiveNode child;
        parent.handle = 1;
        child.handle = 2;
        child.parent = &parent;

        MotionEventQueue queue;
        queue.push({MotionEventType::TransitionEnd, &child, "opacity", 0.2});
        queue.push({MotionEventType::TransitionEnd, &parent, "opacity", 0.2});
        const std::vector<MotionDispatch> first = queue.drain();
        queue.push({MotionEventType::TransitionEnd, &parent, "opacity", 0.2});
        const std::vector<MotionDispatch> second = queue.drain();

        REQUIRE(first.size() == 2);
        REQUIRE(second.size() == 1);
        CHECK(first[0].json != first[1].json);
        CHECK(first[1].json != second[0].json);
        CHECK(first[1].json ==
              R"({"type":"transitionend","propertyName":"opacity","elapsedTime":0.2,"pseudoElement":"","seq":2})");
    }

    TEST_CASE("motion events: a destroyed node's queued events are dropped") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 10ms"})");
        t.props(box, R"({"opacity":1})");
        REQUIRE(t.layout.hasMotionEvents());
        t.layout.removeChild(t.root, box);
        t.layout.detach(box);

        CHECK_FALSE(t.layout.hasMotionEvents());
    }

    TEST_CASE("motion events: a drained event names its type so a host can skip unheard types") {
        MotionTree t;
        auto *box = t.add(t.root, R"({"opacity":0,"transition":"opacity 100ms linear"})");
        t.props(box, R"({"opacity":1})");
        t.tick(50.0);
        const std::vector<MotionDispatch> dispatches = t.layout.takeMotionEvents();

        REQUIRE_FALSE(dispatches.empty());
        CHECK(std::string(dispatches.front().type) == "transitionrun");
        for (const MotionDispatch &d: dispatches) CHECK(std::string(d.type) == MotionTree::field(d.json, "type"));
    }
}
