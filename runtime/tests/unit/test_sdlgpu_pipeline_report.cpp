#include <doctest/doctest.h>

#include "engine_test_support.h"

#include "render/backend/sdlgpu/pipeline_report.h"

namespace creact::test {
    namespace {
        PipelineStatus everythingLoaded() {
            PipelineStatus status;
            status.box = true;
            status.text = true;
            status.image = true;
            status.blur = true;
            status.effects = true;

            return status;
        }
    }

    TEST_CASE("SDL GPU pipeline report: with every shader loaded nothing is reported") {
        LogCapture log;
        reportPipelineStatus("spv", "assets", everythingLoaded());

        CHECK(log.all().empty());
    }

    TEST_CASE("SDL GPU pipeline report: a missing core shader names its blobs and says the host is not created") {
        LogCapture log;
        PipelineStatus status = everythingLoaded();
        status.text = false;
        reportPipelineStatus("spv", "assets", status);

        CHECK(log.contains("missing 1 of its 3 core pipelines"));
        CHECK(log.contains("host is not created"));
        CHECK(log.contains("text.vert.spv + text.frag.spv"));
        CHECK_FALSE(log.contains("box.vert.spv"));
    }

    TEST_CASE("SDL GPU pipeline report: no usable blob format counts every core pipeline as missing") {
        LogCapture log;
        reportPipelineStatus(nullptr, "assets", everythingLoaded());

        CHECK(log.contains("no shader format creact can load"));
        CHECK(log.contains("missing 3 of its 3 core pipelines"));
    }

    TEST_CASE("SDL GPU pipeline report: missing blur and effect shaders each warn about what is disabled") {
        LogCapture log;
        PipelineStatus status = everythingLoaded();
        status.blur = false;
        status.effects = false;
        reportPipelineStatus("spv", "assets", status);

        CHECK(log.contains("no blur pipeline"));
        CHECK(log.contains("no effect pipeline"));
        CHECK_FALSE(log.contains("host is not created"));
    }
}
