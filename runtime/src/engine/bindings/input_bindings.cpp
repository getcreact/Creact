#include "engine/bindings/input_bindings.h"

#include "engine/bindings/binding_support.h"
#include "engine/bindings/bindings.h"
#include "engine/js_exceptions.h"
#include "engine/js_values.h"
#include "engine/runtime_impl.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        constexpr uint32_t kEveryHandle = 0;
        constexpr int64_t kInputStopped = 1;
        constexpr int64_t kInputDefaultPrevented = 2;

        JSValue jsSubscribe(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1) return JS_NewInt64(ctx, 0);

            const uint32_t handle = argc == 1 ? kEveryHandle : js::toU32(ctx, argv[0]);
            JSValueConst fn = argc == 1 ? argv[0] : argv[1];
            if (!JS_IsFunction(ctx, fn)) return JS_NewInt64(ctx, 0);

            const uint64_t token = impl->input.nextToken++;
            impl->input.byToken[token] = {handle, JS_DupValue(ctx, fn)};

            return JS_NewInt64(ctx, int64_t(token));
        }

        JSValue jsUnsubscribe(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1) return JS_UNDEFINED;

            auto &byToken = impl->input.byToken;
            auto it = byToken.find(uint64_t(js::toI64(ctx, argv[0])));
            if (it == byToken.end()) return JS_UNDEFINED;

            JS_FreeValue(ctx, it->second.fn);
            byToken.erase(it);

            return JS_UNDEFINED;
        }

        std::vector<std::string> splitTypes(std::string_view list) {
            std::vector<std::string> types;
            while (!list.empty()) {
                const size_t end = std::min(list.find(' '), list.size());
                if (end > 0) types.emplace_back(list.substr(0, end));

                list.remove_prefix(std::min(end + 1, list.size()));
            }

            return types;
        }

        JSValue jsSetQuietEvents(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
            auto *impl = runtimeImpl(ctx);
            if (!impl || argc < 1) return JS_UNDEFINED;

            impl->input.quietTypes = splitTypes(js::BorrowedString(ctx, argv[0]).view());

            return JS_UNDEFINED;
        }

        std::vector<InputSubscriber> subscribersFor(JSContext *ctx, InputSubscribers &subscribers, uint32_t handle) {
            std::vector<InputSubscriber> matching = std::exchange(subscribers.spareMatching, {});
            for ([[maybe_unused]] const auto &[token, sub]: subscribers.byToken) {
                if (sub.handle == kEveryHandle || sub.handle == handle) {
                    matching.push_back({sub.handle, JS_DupValue(ctx, sub.fn)});
                }
            }

            return matching;
        }

        void keepForNextDispatch(InputSubscribers &subscribers, std::vector<InputSubscriber> matching) {
            matching.clear();
            subscribers.spareMatching = std::move(matching);
        }

        InputDispatchResult subscriberVerdict(JSContext *ctx, JSValueConst result) {
            if (!JS_IsNumber(result)) return {JS_ToBool(ctx, result) > 0, false};

            const int64_t flags = js::toI64(ctx, result);

            return {(flags & kInputStopped) != 0, (flags & kInputDefaultPrevented) != 0};
        }

        InputDispatchResult callSubscriber(JSContext *ctx, const InputSubscriber &sub, JSValueConst handleArg,
                                           JSValueConst jsonArg) {
            JSValueConst withHandle[2] = {handleArg, jsonArg};
            JSValueConst eventOnly[1] = {jsonArg};
            const bool global = sub.handle == kEveryHandle;
            JSValue result = js::callReportingErrors(ctx, sub.fn, global ? 2 : 1, global ? withHandle : eventOnly,
                                                     "input subscriber");
            const InputDispatchResult verdict = subscriberVerdict(ctx, result);
            JS_FreeValue(ctx, result);

            return verdict;
        }
    }

    void installInputBindings(JSRuntime::Impl &impl) {
        bindings::defineFunction<jsSubscribe>(impl.ctx, impl.inputNs, "subscribe", 2);
        bindings::defineFunction<jsUnsubscribe>(impl.ctx, impl.inputNs, "unsubscribe", 1);
        bindings::defineFunction<jsSetQuietEvents>(impl.ctx, impl.inputNs, "setQuietEvents", 1);
    }

    bool inputTypeWanted(const InputSubscribers &subscribers, std::string_view type) {
        return std::find(subscribers.quietTypes.begin(), subscribers.quietTypes.end(), type) ==
               subscribers.quietTypes.end();
    }

    InputDispatchResult dispatchToInputSubscribers(JSRuntime::Impl &impl, uint32_t handle, std::string_view eventJSON) {
        JSContext *ctx = impl.ctx;
        JSValue handleArg = JS_NewUint32(ctx, handle);
        JSValue jsonArg = JS_NewStringLen(ctx, eventJSON.data(), eventJSON.size());
        InputDispatchResult combined;
        std::vector<InputSubscriber> matching = subscribersFor(ctx, impl.input, handle);
        for (const InputSubscriber &sub: matching) {
            const InputDispatchResult verdict = callSubscriber(ctx, sub, handleArg, jsonArg);
            combined.stopped = combined.stopped || verdict.stopped;
            combined.defaultPrevented = combined.defaultPrevented || verdict.defaultPrevented;

            JS_FreeValue(ctx, sub.fn);
        }
        keepForNextDispatch(impl.input, std::move(matching));
        JS_FreeValue(ctx, handleArg);
        JS_FreeValue(ctx, jsonArg);

        return combined;
    }

    void releaseInputSubscribers(JSContext *ctx, InputSubscribers &subscribers) {
        for ([[maybe_unused]] auto &[token, sub]: subscribers.byToken) {
            JS_FreeValue(ctx, sub.fn);
        }
        subscribers.byToken.clear();
    }
}
