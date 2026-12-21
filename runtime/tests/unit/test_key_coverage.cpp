#include "buffered_log.h"
#include "key_consumer.h"
#include "paint_key_fixture.h"

#include "diagnostics/log.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
#include "protocol/interned_table.inc"

        struct CapturedLog {
            std::vector<std::string> warnings;

            CapturedLog() {
                creact::diag::setLogSink([this](creact::diag::LogLevel level, const char *msg) {
                    if (level == creact::diag::LogLevel::Warn) warnings.emplace_back(msg);
                });
            }

            ~CapturedLog() { installBufferedLogSink(); }
        };
    }

    TEST_CASE("key coverage: only the keys the JS side keeps for itself lack a native consumer") {
        std::vector<std::string> unhandled;
        for (unsigned i = 0; i < kStaticPropKeyCount; ++i) {
            if (nativeConsumerOf(kStaticPropKeys[i]) == KeyConsumer::None) {
                unhandled.emplace_back(kStaticPropKeys[i]);
            }
        }
        std::ranges::sort(unhandled);

        const std::vector<std::string> readOnlyByJs = {"id", "name", "testID"};
        CHECK(unhandled == readOnlyByJs);
    }

    TEST_CASE("key coverage: registered keys route to their paint or layout handler") {
        for (const char *key:
             {"fontStyle", "textDecorationLine", "visibility", "outlineOffset", "borderTopStyle", "translate",
              "transformOrigin", "lineClamp", "overscrollBehaviorY", "willChange", "appearance", "tint"}) {
            INFO(key);
            CHECK(nativeConsumerOf(key) == KeyConsumer::Paint);
        }
        for (const char *key: {"boxSizing", "justifyItems", "justifySelf"}) {
            INFO(key);
            CHECK(nativeConsumerOf(key) == KeyConsumer::Layout);
        }
    }

    TEST_CASE("key coverage: documented no-ops and aliases do not warn") {
        CapturedLog log;
        PaintKeyFixture f;

        f.with(R"({"appearance":"none"})");
        f.with(R"({"willChange":"transform"})");
        auto *n = f.with(R"({"tint":"#112233"})");

        CHECK(log.warnings.empty());
        CHECK(n->media().imageTint.r == doctest::Approx(0x11 / 255.0f));
    }
}
