#include <doctest/doctest.h>

#include "engine/bindings/time_zone_hook.h"
#include "engine/bindings/web_platform.h"
#include "engine_test_support.h"
#include "skipped_cases.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace creact::test {
    namespace {
        constexpr int64_t kDayMs = 86400000;

        int64_t daysFromCivil(int64_t y, unsigned m, unsigned d) {
            y -= m <= 2;
            const int64_t era = (y >= 0 ? y : y - 399) / 400;
            const auto yoe = unsigned(y - era * 400);
            const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
            const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;

            return era * 146097 + int64_t(doe) - 719468;
        }

        int64_t euSwitchMs(int64_t year, unsigned month) {
            int64_t last = daysFromCivil(year, month + 1, 1) - 1;
            const int64_t weekday = ((last % 7) + 11) % 7;
            last -= weekday;

            return last * kDayMs + 3600000;
        }

        class AmsterdamPlatform : public IWebPlatform {
        public:
            int calls = 0;

            std::optional<int32_t> timeZoneOffsetMinutesEast(double utcMs) override {
                ++calls;
                const auto ms = int64_t(std::floor(utcMs));
                const int64_t year = 1970 + int64_t(std::floor(double(ms) / (365.2425 * kDayMs)));
                const bool summer = ms >= euSwitchMs(year, 3) && ms < euSwitchMs(year, 10);

                return summer ? 120 : 60;
            }
        };

        class TokyoPlatform : public IWebPlatform {
        public:
            std::optional<int32_t> timeZoneOffsetMinutesEast(double) override { return 540; }
        };

        class ThrowingPlatform : public IWebPlatform {
        public:
            std::optional<int32_t> timeZoneOffsetMinutesEast(double) override {
                throw std::runtime_error("time zone lookup failed");
            }
        };

        template<typename Platform = AmsterdamPlatform>
        struct PlatformEngine {
            RecordingDriver driver;
            Platform platform;
            JSRuntime rt;

            PlatformEngine() : rt(options(&driver, &platform)) {
                std::string err;
                REQUIRE_MESSAGE(rt.init(&err), err);
            }

            static JSRuntime::Options options(RecordingDriver *d, IWebPlatform *p) {
                JSRuntime::Options o;
                o.driver = d;
                o.platform = p;

                return o;
            }

            bool holds(const std::string &expression) {
                std::string err;
                const bool ok = rt.evalBundle("if (!(" + expression + ")) throw new Error('expected: ' + " +
                                                  EngineFixture::quoted(expression) + ");",
                                              "<tz-test>", &err);
                if (!ok) MESSAGE(err);

                return ok;
            }
        };
    }

    TEST_CASE("timezone: QuickJS carries creact's time zone patch") {
        CHECK(timeZoneHookAvailable());
    }

    TEST_CASE("timezone: the platform answers per date, on both sides of a DST change") {
        if (!timeZoneHookAvailable()) CREACT_SKIP_CASE(Other, "QuickJS was built without the time zone patch");

        PlatformEngine<> e;
        CHECK(e.holds("new Date(Date.UTC(2026, 2, 29, 0, 59)).getTimezoneOffset() === -60"));
        CHECK(e.holds("new Date(Date.UTC(2026, 2, 29, 1, 0)).getTimezoneOffset() === -120"));
        CHECK(e.holds("new Date(Date.UTC(2026, 2, 29, 0, 59)).getHours() === 1"));
        CHECK(e.holds("new Date(Date.UTC(2026, 2, 29, 1, 0)).getHours() === 3"));
        CHECK(e.holds("new Date(Date.UTC(2026, 9, 25, 0, 59)).getTimezoneOffset() === -120"));
        CHECK(e.holds("new Date(Date.UTC(2026, 9, 25, 1, 0)).getTimezoneOffset() === -60"));
        CHECK(e.holds("new Date(2026, 0, 15, 12).toISOString() === '2026-01-15T11:00:00.000Z'"));
        CHECK(e.holds("new Date(2026, 6, 15, 12).toISOString() === '2026-07-15T10:00:00.000Z'"));
        CHECK(e.holds("new Date(2026, 6, 15, 12).toString().indexOf('GMT+0200') > 0"));
        CHECK(e.holds("new Date(2026, 0, 15, 12).toString().indexOf('GMT+0100') > 0"));
        CHECK(e.platform.calls > 0);
    }

    TEST_CASE("timezone: the hook goes away with the runtime that installed it") {
        if (!timeZoneHookAvailable()) CREACT_SKIP_CASE(Other, "QuickJS was built without the time zone patch");

        PlatformEngine<> e;
        CHECK(e.holds("new Date(Date.UTC(2026, 6, 1)).getTimezoneOffset() === -120"));
        e.rt.shutdown();
        const int callsAfterShutdown = e.platform.calls;

        EngineFixture plain;
        CHECK(plain.holds("typeof new Date(Date.UTC(2026, 6, 1)).getTimezoneOffset() === 'number'"));
        CHECK(e.platform.calls == callsAfterShutdown);
    }

    TEST_CASE("timezone: two hosts alive at once each keep their own time zone") {
        if (!timeZoneHookAvailable()) CREACT_SKIP_CASE(Other, "QuickJS was built without the time zone patch");

        PlatformEngine<> amsterdam;
        PlatformEngine<TokyoPlatform> tokyo;

        CHECK(amsterdam.holds("new Date(Date.UTC(2026, 6, 1)).getTimezoneOffset() === -120"));
        CHECK(tokyo.holds("new Date(Date.UTC(2026, 6, 1)).getTimezoneOffset() === -540"));
        CHECK(amsterdam.holds("new Date(2026, 6, 1, 12).toISOString() === '2026-07-01T10:00:00.000Z'"));
        CHECK(tokyo.holds("new Date(2026, 6, 1, 12).toISOString() === '2026-07-01T03:00:00.000Z'"));
    }

#if defined(_WIN32)
    TEST_CASE("timezone: without a hook, Windows dates get the offset of their own date") {
        TIME_ZONE_INFORMATION tzi{};
        if (GetTimeZoneInformation(&tzi) == TIME_ZONE_ID_INVALID || tzi.DaylightDate.wMonth == 0) {
            CREACT_SKIP_CASE(Other, "this machine's time zone has no daylight saving");
        }

        const int standard = int(tzi.Bias + tzi.StandardBias);
        const int daylight = int(tzi.Bias + tzi.DaylightBias);
        EngineFixture f;
        const std::string jan = "new Date(2026, 0, 15, 12).getTimezoneOffset()";
        const std::string jul = "new Date(2026, 6, 15, 12).getTimezoneOffset()";
        const bool northern = tzi.DaylightDate.wMonth < tzi.StandardDate.wMonth;
        CHECK(f.holds(jan + " === " + std::to_string(northern ? standard : daylight)));
        CHECK(f.holds(jul + " === " + std::to_string(northern ? daylight : standard)));
    }
#endif

    TEST_CASE("timezone: a hook that throws is reported and dates fall back to the system time zone") {
        if (!timeZoneHookAvailable()) CREACT_SKIP_CASE(Other, "QuickJS was built without the time zone patch");

        LogCapture log;
        PlatformEngine<ThrowingPlatform> engine;

        CHECK(engine.holds("Number.isFinite(new Date(2026, 6, 1, 12).getTimezoneOffset())"));
        CHECK(log.contains("time zone offset hook threw"));
    }
}
