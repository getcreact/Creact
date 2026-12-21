#include <doctest/doctest.h>

#include "buffered_log.h"
#include "layout_fixture.h"
#include "scroller_builders.h"

#include "diagnostics/log.h"

#include <string>
#include <string_view>
#include <vector>

namespace creact::test {
    namespace {
        struct CapturedLog {
            std::vector<std::string> warnings;

            CapturedLog() {
                diag::resetWarnOnce();
                diag::setLogSink([this](diag::LogLevel level, const char *msg) {
                    if (level == diag::LogLevel::Warn) warnings.emplace_back(msg);
                });
            }

            ~CapturedLog() { installBufferedLogSink(); }

            CapturedLog(const CapturedLog &) = delete;

            CapturedLog &operator=(const CapturedLog &) = delete;

            size_t count(std::string_view needle) const {
                size_t n = 0;
                for (const std::string &w: warnings) {
                    if (w.find(needle) != std::string::npos) ++n;
                }

                return n;
            }
        };
    }

    TEST_CASE("scroll keys: overscroll behavior takes one value per axis and resets on null") {
        LayoutTree t;
        PrimitiveNode *n = t.add(t.root, R"({"overscrollBehavior":"contain none"})");
        CHECK(n->scroll.style.overscrollX == OverscrollBehavior::Contain);
        CHECK(n->scroll.style.overscrollY == OverscrollBehavior::None);

        t.props(n, R"({"overscrollBehavior":null,"overscrollBehaviorY":"contain"})");
        CHECK(n->scroll.style.overscrollX == OverscrollBehavior::Auto);
        CHECK(n->scroll.style.overscrollY == OverscrollBehavior::Contain);
    }

    TEST_CASE("scroll keys: touch action parses its keywords and resets to auto on null") {
        CapturedLog log;
        LayoutTree t;
        PrimitiveNode *n = t.add(t.root, R"({"touchAction":"pan-y pinch-zoom"})");
        CHECK(n->scroll.style.touchAction == (TouchAction::PanY | TouchAction::PinchZoom));

        t.props(n, R"({"touchAction":"manipulation"})");
        CHECK(n->scroll.style.touchAction == TouchAction::Manipulation);

        t.props(n, R"({"touchAction":"none"})");
        CHECK(n->scroll.style.touchAction == TouchAction::None);

        t.props(n, R"({"touchAction":null})");
        CHECK(n->scroll.style.touchAction == TouchAction::Auto);
        CHECK(log.warnings.empty());
    }

    TEST_CASE("scroll keys: an unknown touch action warns and keeps the previous value") {
        CapturedLog log;
        LayoutTree t;
        PrimitiveNode *n = t.add(t.root, R"({"touchAction":"none"})");

        t.props(n, R"({"touchAction":"sideways"})");

        CHECK(n->scroll.style.touchAction == TouchAction::None);
        CHECK(log.count("touchAction") == 1);
    }

    TEST_CASE("scroll keys: smooth scroll behavior is set by smooth and cleared by null") {
        LayoutTree t;
        PrimitiveNode *n = t.add(t.root, R"({"scrollBehavior":"smooth"})");
        CHECK(n->scroll.style.smooth);

        t.props(n, R"({"scrollBehavior":null})");
        CHECK_FALSE(n->scroll.style.smooth);
    }

    TEST_CASE("scroll keys: user select accepts none and auto quietly and warns once for text") {
        CapturedLog log;
        LayoutTree t;
        PrimitiveNode *n = t.add(t.root, R"({"userSelect":"none"})");
        t.props(n, R"({"userSelect":"auto"})");
        CHECK(log.warnings.empty());

        t.props(n, R"({"userSelect":"text"})");
        t.props(n, R"({"userSelect":"all"})");
        CHECK(log.count("user-select") == 1);
    }

    TEST_CASE("scroll keys: a scroll y prop sets the offset") {
        LayoutTree t;
        PrimitiveNode *s = t.add(t.root, kScroller);
        t.add(s, R"({"height":2000,"flexShrink":0})");
        t.settle();

        t.props(s, R"({"scrollY":120})");
        t.settle();

        CHECK(s->layout.scrollY == doctest::Approx(120.0f));
    }
}
