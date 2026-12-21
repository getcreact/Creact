#include <doctest/doctest.h>

#include "buffered_log.h"
#include "layout_fixture.h"

#include "diagnostics/log.h"

#include <string>
#include <vector>

namespace creact::test {
    namespace {
        struct CapturedWarnings {
            std::vector<std::string> lines;

            CapturedWarnings() {
                creact::diag::resetWarnOnce("test:");
                creact::diag::setLogSink([this](creact::diag::LogLevel level, const char *msg) {
                    if (level == creact::diag::LogLevel::Warn) lines.emplace_back(msg);
                });
            }

            ~CapturedWarnings() {
                creact::diag::resetWarnOnce("test:");
                installBufferedLogSink();
            }
        };
    }

    TEST_CASE("warn once: logs the first time a key is seen and drops repeats") {
        CapturedWarnings log;
        CHECK(creact::diag::warnOnce("test:a", "unsupported %s (%d)", "thing", 1));
        CHECK_FALSE(creact::diag::warnOnce("test:a", "unsupported %s (%d)", "thing", 2));
        CHECK(creact::diag::warnOnce("test:b", "other"));
        REQUIRE(log.lines.size() == 2);
        CHECK(log.lines[0] == "unsupported thing (1)");
        CHECK(log.lines[1] == "other");
        CHECK(creact::diag::warnOnceCount("test:") == 2);
    }

    TEST_CASE("warn once: a reset only forgets keys with the given prefix") {
        CapturedWarnings log;
        creact::diag::warnOnce("test:x", "x");
        creact::diag::warnOnce("test:y", "y");
        creact::diag::resetWarnOnce("test:x");
        CHECK(creact::diag::warnOnceCount("test:") == 1);
        CHECK(creact::diag::warnOnce("test:x", "x again"));
        CHECK(log.lines.back() == "x again");
    }

    TEST_CASE("warn once: a log record longer than the line buffer arrives in full") {
        CapturedWarnings log;
        const std::string body(5000, 'x');
        CHECK(creact::diag::warnOnce("test:long", "%s<end>", body.c_str()));
        REQUIRE(log.lines.size() == 1);
        CHECK(log.lines[0] == body + "<end>");
    }

    TEST_CASE("warn once: stops remembering a key family at its cap while other families still warn") {
        CapturedWarnings log;
        creact::diag::resetWarnOnce("cap-test:");
        for (int i = 0; i < 300; ++i) creact::diag::warnOnce("cap-test:" + std::to_string(i), "value");

        CHECK(creact::diag::warnOnceCount("cap-test:") == 256);
        CHECK(log.lines.size() == 256);
        CHECK(creact::diag::warnOnce("test:other-family", "other"));

        creact::diag::resetWarnOnce("cap-test:");
        CHECK(creact::diag::warnOnce("cap-test:again", "after reset"));
        creact::diag::resetWarnOnce("cap-test:");
    }

    TEST_CASE("warn once: unsupported transform values stop warning once the remembered set is full") {
        CapturedWarnings log;
        LayoutTree tree;
        creact::PrimitiveNode *box = tree.add(tree.root);
        constexpr int kFrames = 400;
        for (int i = 0; i < kFrames; ++i) {
            tree.props(box, R"J({"transform":"rotateX()J" + std::to_string(i) + R"J(deg)"})J");
        }

        CHECK(log.lines.size() <= 256);
    }
}
