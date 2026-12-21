#include "render/backend/sdlgpu/lazy_pipeline_state.h"

#include <doctest/doctest.h>

namespace creact::test {
    namespace {
        struct CountingBuild {
            int calls = 0;
            bool succeeds = true;

            bool operator()() {
                ++calls;

                return succeeds;
            }
        };
    }

    TEST_CASE("lazy pipeline state: missing shaders are unavailable and never build") {
        LazyPipelineState state;
        state.shadersLoaded(false);
        CountingBuild build;

        CHECK_FALSE(state.available());
        CHECK_FALSE(state.ensureBuilt(build));
        CHECK(build.calls == 0);
    }

    TEST_CASE("lazy pipeline state: loaded shaders are available but not built until first use") {
        LazyPipelineState state;
        state.shadersLoaded(true);

        CHECK(state.available());
        CHECK_FALSE(state.built());
    }

    TEST_CASE("lazy pipeline state: the first use builds once, later uses reuse it") {
        LazyPipelineState state;
        state.shadersLoaded(true);
        CountingBuild build;

        CHECK(state.ensureBuilt(build));
        CHECK(state.ensureBuilt(build));
        CHECK(state.built());
        CHECK(state.available());
        CHECK(build.calls == 1);
    }

    TEST_CASE("lazy pipeline state: a failed build is not retried and leaves the pipeline unavailable") {
        LazyPipelineState state;
        state.shadersLoaded(true);
        CountingBuild build;
        build.succeeds = false;

        CHECK_FALSE(state.ensureBuilt(build));
        CHECK_FALSE(state.ensureBuilt(build));
        CHECK_FALSE(state.available());
        CHECK(build.calls == 1);
    }

    TEST_CASE("lazy pipeline state: a reset pipeline is unavailable again") {
        LazyPipelineState state;
        state.shadersLoaded(true);
        CountingBuild build;
        REQUIRE(state.ensureBuilt(build));

        state.reset();
        CHECK_FALSE(state.available());
        CHECK_FALSE(state.built());
    }
}
