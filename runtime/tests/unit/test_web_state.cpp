#include <doctest/doctest.h>

#include "engine/bindings/web_state.h"

#include <quickjs.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        struct BareQuickJs {
            std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> runtime{JS_NewRuntime(), &JS_FreeRuntime};
            std::unique_ptr<JSContext, decltype(&JS_FreeContext)> context{
                JS_NewContext(runtime.get()), &JS_FreeContext
            };
            JSContext *ctx = context.get();

            JSValue eval(const std::string &source) const {
                return JS_Eval(ctx, source.c_str(), source.size(), "<test>", JS_EVAL_TYPE_GLOBAL);
            }

            int64_t liveObjects() const {
                JS_RunGC(runtime.get());
                JSMemoryUsage usage{};
                JS_ComputeMemoryUsage(runtime.get(), &usage);

                return usage.obj_count;
            }
        };
    }

    TEST_CASE("web state: pending callbacks free a replaced function, hand each one out once and release the rest") {
        BareQuickJs js;
        const int64_t before = js.liveObjects();
        creact::PendingCallbacks pending;
        const JSValue first = js.eval("(() => 1)");
        const JSValue second = js.eval("(() => 2)");
        pending.add(js.ctx, 1, first);
        pending.add(js.ctx, 1, second);
        pending.add(js.ctx, 2, second);
        JS_FreeValue(js.ctx, first);
        JS_FreeValue(js.ctx, second);

        CHECK(JS_IsUndefined(pending.take(99)));
        const JSValue taken = pending.take(1);
        const JSValue result = JS_Call(js.ctx, taken, JS_UNDEFINED, 0, nullptr);
        CHECK(JS_VALUE_GET_INT(result) == 2);
        JS_FreeValue(js.ctx, result);
        JS_FreeValue(js.ctx, taken);
        CHECK_FALSE(pending.contains(1));

        CHECK(pending.releaseAll(js.ctx) == std::vector<uint64_t>{2});
        CHECK_FALSE(pending.contains(2));
        CHECK(js.liveObjects() == before);
    }
}
