#ifndef CREACT_TESTS_UNIT_PAINT_WARNING_FIXTURE_H
#define CREACT_TESTS_UNIT_PAINT_WARNING_FIXTURE_H

#include "engine_test_support.h"
#include "paint_key_fixture.h"

#include "diagnostics/log.h"
#include "render/primitive_node.h"
#include "render/text_params.h"

#include <string>

namespace creact::test {
    struct PaintWarningFixture : PaintKeyFixture {
        LogCapture log;

        PaintWarningFixture() { creact::diag::resetWarnOnce("paint-value:"); }

        ~PaintWarningFixture() { creact::diag::resetWarnOnce("paint-value:"); }

        creact::PrimitiveNode *changed(const std::string &before, const std::string &after) {
            creact::PrimitiveNode *n = with(before);
            props(n, after);

            return n;
        }

        const creact::TextParams &textOf(const std::string &json) { return with(json)->paint.text; }
    };
}

#endif
