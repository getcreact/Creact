#include "assets/asset_names.h"
#include "bundle_host_fixture.h"
#include "creact/creact.h"
#include "creact/creact.hpp"
#include "memory_host.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace creact::test {
    namespace asset_names = creact::asset_names;

    namespace {
        class SelfReplacingRouter final : public creact::IBridgeRouter {
        public:
            SelfReplacingRouter(creact::Host *host, bool *destroyedMidCall, RecordingRouter *next)
                : host_(host), destroyedMidCall_(destroyedMidCall), next_(next) {}

            ~SelfReplacingRouter() override {
                if (dispatching_) *destroyedMidCall_ = true;
            }

            void onDispatch(std::string_view json) override {
                dispatching_ = true;
                host_->adoptRouter(std::make_unique<ForwardingRouter>(next_));
                next_->onDispatch(json);
                dispatching_ = false;
            }

            void onQuery(std::string, std::string, std::function<void(bool, std::string)> done) override {
                done(false, "unused");
            }

        private:
            class ForwardingRouter final : public creact::IBridgeRouter {
            public:
                explicit ForwardingRouter(RecordingRouter *to) : to_(to) {}

                void onDispatch(std::string_view json) override { to_->onDispatch(json); }

                void onQuery(std::string name, std::string payload,
                             std::function<void(bool, std::string)> done) override {
                    to_->onQuery(std::move(name), std::move(payload), std::move(done));
                }

            private:
                RecordingRouter *to_;
            };

            creact::Host *host_;
            bool *destroyedMidCall_;
            RecordingRouter *next_;
            bool dispatching_ = false;
        };
    }

    TEST_CASE("host lifecycle: an adopted router receives the live runtime's dispatches") {
        BundleHost h(kEchoBundle);
        auto adopted = std::make_unique<RecordingRouter>();
        RecordingRouter *const adoptedView = adopted.get();
        h.host.adoptRouter(std::move(adopted));

        h.host.pushEvent("{\"x\":1}");
        settle(h.host);

        CHECK(adoptedView->count() == 1);
        CHECK(h.router.count() == 0);

        auto replacement = std::make_unique<RecordingRouter>();
        RecordingRouter *const replacementView = replacement.get();
        h.host.adoptRouter(std::move(replacement));
        h.host.reload();
        h.host.pushEvent("{\"x\":2}");
        settle(h.host);

        CHECK(replacementView->last() == "{\"x\":2}");
    }

    TEST_CASE("host lifecycle: a router that adopts its replacement while dispatching finishes its call first") {
        MemoryAssets assets({{asset_names::kBundle, kEchoBundle}});
        RecordingRouter recorded;
        creact::Host host(hostInfo(&assets, nullptr));
        REQUIRE(host.ok());
        bool destroyedMidCall = false;
        host.adoptRouter(std::make_unique<SelfReplacingRouter>(&host, &destroyedMidCall, &recorded));

        host.pushEvent("{\"n\":1}");
        settle(host);
        host.pushEvent("{\"n\":2}");
        settle(host);

        CHECK_FALSE(destroyedMidCall);
        CHECK(recorded.count() == 2);
    }

    TEST_CASE("host lifecycle: an adopted asset source serves the next reload") {
        BundleHost h("__cr_native.dispatch('v1');");
        REQUIRE(h.router.last() == "v1");

        h.host.adoptAssetSource(std::make_unique<MemoryAssets>(
            std::map<std::string, std::string>{{asset_names::kBundle, "__cr_native.dispatch('v2');"}}));
        h.host.reload();
        settle(h.host);

        CHECK(h.router.last() == "v2");
    }

    TEST_CASE("host lifecycle: a failed hot reload shows up in lastError") {
        BundleHost h(kEchoBundle);
        REQUIRE(std::string(h.host.lastError()).empty());

        h.host.adoptAssetSource(std::make_unique<MemoryAssets>(std::map<std::string, std::string>{}));
        h.host.reload();
        settle(h.host);

        CHECK(std::string(h.host.lastError()).find("hot reload failed") != std::string::npos);
        CHECK(h.host.reloadCount() == 0);
    }

    TEST_CASE("host lifecycle: an exception from a sink stays inside creact and lands in lastError") {
        BundleHost h(kEchoBundle);
        const auto exploding = [](bool, float, float, float, float, float) {
            throw std::runtime_error("sink exploded");
        };

        CHECK_NOTHROW(h.host.setTextInputSink(exploding));
        CHECK_NOTHROW(settle(h.host));
        CHECK(std::string(h.host.lastError()).find("sink exploded") != std::string::npos);
    }

    TEST_CASE("host lifecycle: the bytecode cache is off unless a path is given") {
        MemoryAssets assets({{asset_names::kBundle, kEchoBundle}});
        RecordingRouter router;
        const std::filesystem::path root = std::filesystem::temp_directory_path() / "creact-unit-tests-cache-probe";
        std::filesystem::create_directories(root);
        creact::Host::CreateInfo info = hostInfo(&assets, &router);
        info.assetsRoot = root.string();
        {
            const creact::Host host(std::move(info));
            REQUIRE(host.ok());
        }

        CHECK_FALSE(std::filesystem::exists(root / "app.bundle.qbc"));
        std::filesystem::remove_all(root);
    }

    TEST_CASE("host lifecycle: the next deadline of a null host says tick now") {
        CHECK(creact_host_next_deadline(nullptr) == 0.0f);
    }
}
