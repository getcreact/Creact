#include <doctest/doctest.h>

#include "string_search.h"
#include "web_sink_fixture.h"

#include "host/host_impl.h"
#include "host/platform_conventions.h"
#include "host/platform_conventions_json.h"

#include <cstdint>
#include <string>

namespace creact::test {
    namespace {
        bool onTimeZone(void *user, double utcMs, int32_t *minutesEast) {
            *static_cast<double *>(user) = utcMs;
            *minutesEast = 60;

            return true;
        }
    }

    TEST_CASE("web conventions: locale, languages and time_zone reach __cr_viewport.conventions") {
        EvalHost js;
        creact_platform_conventions conventions{};
        conventions.struct_size = sizeof(conventions);
        conventions.locale = "nl_NL";
        conventions.languages = "nl-NL, en-US,,";
        conventions.time_zone = "Europe/Amsterdam";
        creact_host_create_info ci = js.info();
        ci.conventions = &conventions;
        HostGuard guard(ci);
        REQUIRE(creact_host_ok(guard.host));

        const auto conventionsJson = [&] { return js.eval(guard.host, "JSON.stringify(__cr_viewport.conventions)"); };
        std::string json = conventionsJson();
        CHECK(contains(json, "\"locale\":\"nl-NL\""));
        CHECK(contains(json, "\"languages\":[\"nl-NL\",\"en-US\"]"));
        CHECK(contains(json, "\"timeZone\":\"Europe/Amsterdam\""));

        creact_platform_conventions live{};
        live.struct_size = sizeof(live);
        live.locale = "de-DE";
        live.time_zone = "Etc/GMT+5";
        creact_host_set_platform_conventions(guard.host, &live);
        json = conventionsJson();
        CHECK(contains(json, "\"locale\":\"de-DE\""));
        CHECK(contains(json, "\"languages\":[\"de-DE\"]"));
        CHECK(contains(json, "\"timeZone\":\"Etc/GMT+5\""));

        live.locale = "en US!";
        live.languages = "fr-FR,<b>";
        live.time_zone = "Europe/Amsterdam; rm";
        creact_host_set_platform_conventions(guard.host, &live);
        const std::string error = creact_host_last_error(guard.host);
        CHECK(contains(error, "invalid locale en US!"));
        CHECK(contains(error, "invalid languages entry <b>"));
        CHECK(contains(error, "invalid time_zone"));
        json = conventionsJson();
        CHECK(contains(json, "\"locale\":\"\""));
        CHECK(contains(json, "\"languages\":[\"fr-FR\"]"));
        CHECK(contains(json, "\"timeZone\":\"\""));
    }

    TEST_CASE("web conventions: the resolver keeps an empty locale and zone empty") {
        std::string problems;
        const creact::PlatformConventions c = creact::resolvePlatformConventions({}, &problems);
        CHECK(problems.empty());
        CHECK(c.locale.empty());
        CHECK(c.languages.empty());
        CHECK(c.timeZone.empty());

        const std::string json = creact::platformConventionsJson(c).str();
        CHECK(contains(json, "\"locale\":\"\",\"languages\":[],\"timeZone\":\"\""));
    }

    TEST_CASE("web conventions: the time zone sink is what IWebPlatform::timeZoneOffsetMinutesEast answers") {
        EvalHost js;
        HostGuard guard(js.info());
        REQUIRE(creact_host_ok(guard.host));

        CHECK_FALSE(guard.host->webPlatform().timeZoneOffsetMinutesEast(1.0e12));

        double askedFor = 0.0;
        creact_host_set_time_zone_offset(guard.host, &onTimeZone, &askedFor);
        CHECK(guard.host->webPlatform().timeZoneOffsetMinutesEast(1.0e12) == 60);
        CHECK(askedFor == 1.0e12);

        creact_host_set_time_zone_offset(guard.host, nullptr, nullptr);
        CHECK_FALSE(guard.host->webPlatform().timeZoneOffsetMinutesEast(1.0e12));
    }
}
