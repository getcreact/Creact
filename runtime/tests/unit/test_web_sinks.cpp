#include <doctest/doctest.h>

#include "file_fixtures.h"
#include "memory_host.h"
#include "web_sink_fixture.h"

#include "host/host_impl.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <optional>
#include <span>
#include <string>

namespace creact::test {
    namespace {
        struct UrlProbe {
            std::string url;
            bool accept = true;
        };

        bool onOpenUrl(void *user, const char *url) {
            auto *p = static_cast<UrlProbe *>(user);
            p->url = url;

            return p->accept;
        }

        bool onRandom(void *, uint8_t *out, size_t len) {
            std::memset(out, 0x42, len);

            return true;
        }

        struct ClipProbe {
            std::string written;
        };

        bool onClipWrite(void *user, const char *utf8) {
            static_cast<ClipProbe *>(user)->written = utf8;

            return true;
        }

        void onClipRead(void *, creact_clipboard_done_fn done, void *request) {
            done(request, "from os", true);
        }
    }

    TEST_CASE("web sinks: storage_dir in creact_host_create_info persists localStorage") {
        TempDir temp("web_sinks_storage");
        const std::string dir = (temp.path() / "app data").string();
        EvalHost js;
        {
            creact_host_create_info ci = js.info();
            ci.storage_dir = dir.c_str();
            HostGuard guard(ci);
            REQUIRE(creact_host_ok(guard.host));
            CHECK(js.eval(guard.host, "__cr_platform.storagePersistent()") == "true");
            CHECK(js.eval(guard.host, "__cr_platform.storageSave('{\"theme\":\"dark\"}')") == "undefined");
            const std::filesystem::path file = temp.path() / "app data" / "localStorage.json";
            CHECK(readOnceWritten(file, "{\"theme\":\"dark\"}") == "{\"theme\":\"dark\"}");
        }

        creact_host_create_info ci = js.info();
        ci.storage_dir = dir.c_str();
        HostGuard again(ci);
        CHECK(js.eval(again.host, "__cr_platform.storageLoad()") == "{\"theme\":\"dark\"}");

        HostGuard memoryOnly(js.info());
        CHECK(js.eval(memoryOnly.host, "__cr_platform.storagePersistent()") == "false");
    }

    TEST_CASE("web sinks: open URL, random and clipboard go through the embedder") {
        EvalHost js;
        HostGuard guard(js.info());
        REQUIRE(creact_host_ok(guard.host));

        UrlProbe url;
        creact_host_set_open_url(guard.host, &onOpenUrl, &url);
        CHECK(js.eval(guard.host, "__cr_platform.openUrl('https://example.com/a?b=1')") == "true");
        CHECK(url.url == "https://example.com/a?b=1");
        url.accept = false;
        CHECK(js.eval(guard.host, "__cr_platform.openUrl('mailto:x@y.z')") == "false");
        creact_host_set_open_url(guard.host, nullptr, nullptr);
        CHECK(js.eval(guard.host, "__cr_platform.openUrl('https://example.com')") == "false");

        creact_host_set_random(guard.host, &onRandom, nullptr);
        CHECK(js.eval(guard.host, "var a = new Uint8Array(8); __cr_platform.getRandomValues(a); a.join()") ==
              "66,66,66,66,66,66,66,66");
        creact_host_set_random(guard.host, nullptr, nullptr);
        CHECK(js.eval(guard.host, "__cr_platform.getRandomValues(a); a.join() !== '66,66,66,66,66,66,66,66'") ==
              "true");

        ClipProbe clip;
        creact_host_set_clipboard(guard.host, &onClipWrite, &onClipRead, &clip);
        CHECK(js.eval(guard.host, "__cr_platform.clipboardWriteText('copied')") == "true");
        CHECK(clip.written == "copied");
        CHECK(js.eval(guard.host,
                      "__cr_platform.clipboardReadText(function (t) { __cr_native.dispatch('read ' + t); })") ==
              "true");
        CHECK(js.last() == "read from os");
    }

    TEST_CASE("web sinks: sinks survive a hot reload") {
        EvalHost js;
        HostGuard guard(js.info());
        UrlProbe url;
        creact_host_set_open_url(guard.host, &onOpenUrl, &url);
        creact_host_reload(guard.host);
        settle(guard.host);
        REQUIRE(creact_host_reload_count(guard.host) == 1);
        CHECK(js.eval(guard.host, "__cr_platform.openUrl('https://after.reload/')") == "true");
        CHECK(url.url == "https://after.reload/");
    }

    TEST_CASE("web sinks: Host::setRandom fills a span and Host::setTimeZoneOffset answers an optional") {
        MemoryAssets assets({{creact::asset_names::kBundle, "__cr_native.dispatch('ready');"}});
        RecordingRouter router;
        creact::Host host(hostInfo(&assets, &router));
        REQUIRE(host.ok());
        creact::HostWebPlatform &platform = host.raw()->webPlatform();

        host.setRandom([](std::span<uint8_t> out) {
            std::fill(out.begin(), out.end(), uint8_t(7));

            return true;
        });
        uint8_t bytes[4] = {};
        CHECK(platform.randomBytes(bytes));
        CHECK(bytes[3] == 7);
        host.setRandom({});
        CHECK_FALSE(platform.randomBytes(bytes));

        host.setTimeZoneOffset([](double utcMs) -> std::optional<int32_t> {
            if (utcMs < 0.0) return std::nullopt;

            return 120;
        });
        CHECK(platform.timeZoneOffsetMinutesEast(1.0e12) == 120);
        CHECK_FALSE(platform.timeZoneOffsetMinutesEast(-1.0));
        host.setTimeZoneOffset({});
        CHECK_FALSE(platform.timeZoneOffsetMinutesEast(1.0e12));
    }
}
