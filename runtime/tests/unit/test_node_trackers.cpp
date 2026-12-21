#include "host/node_trackers.h"
#include "render/primitive_node.h"

#include <doctest/doctest.h>

#include <cstddef>

namespace creact::test {
    namespace {
        struct TrackedCounts {
            size_t svgRasters = 0;
            size_t gifs = 0;
            size_t imageLoads = 0;
            size_t caretBlink = 0;

            bool operator==(const TrackedCounts &) const = default;
        };

        TrackedCounts countsOf(NodeTrackers &trackers) {
            return {
                trackers.svgRasters().trackedCount(), trackers.gifs().trackedCount(),
                trackers.imageLoads().trackedCount(), trackers.caretBlink().trackedCount()
            };
        }

        TrackedCounts countsWhileTracked(PrimitiveType type) {
            NodeTrackers trackers;
            PrimitiveNode node;
            node.type = type;
            trackers.track(&node);
            const TrackedCounts tracked = countsOf(trackers);
            trackers.forget(&node);
            CHECK(countsOf(trackers) == TrackedCounts{});

            return tracked;
        }
    }

    TEST_CASE("node trackers: each node type is tracked only by the trackers that animate or load it") {
        CHECK(countsWhileTracked(PrimitiveType::Box) == TrackedCounts{});
        CHECK(countsWhileTracked(PrimitiveType::Svg) == TrackedCounts{.svgRasters = 1});
        CHECK(countsWhileTracked(PrimitiveType::Image) == TrackedCounts{.gifs = 1, .imageLoads = 1});
        CHECK(countsWhileTracked(PrimitiveType::Sprite) == TrackedCounts{.gifs = 1});
        CHECK(countsWhileTracked(PrimitiveType::NineSlice) == TrackedCounts{.gifs = 1});
        CHECK(countsWhileTracked(PrimitiveType::TextInput) == TrackedCounts{.caretBlink = 1});
    }

    TEST_CASE("node trackers: forgetting one node keeps the others tracked") {
        NodeTrackers trackers;
        PrimitiveNode first;
        PrimitiveNode second;
        first.type = PrimitiveType::Image;
        second.type = PrimitiveType::Image;
        trackers.track(&first);
        trackers.track(&second);

        trackers.forget(&first);
        CHECK(countsOf(trackers) == TrackedCounts{.gifs = 1, .imageLoads = 1});
    }
}
