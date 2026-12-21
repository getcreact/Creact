#include "file_fixtures.h"

#include "assets/asset_names.h"
#include "host/file_watch.h"

#include <doctest/doctest.h>

#include <chrono>
#include <filesystem>
#include <string>
#include <system_error>

namespace creact::test {
    namespace asset_names = creact::asset_names;
    namespace fs = std::filesystem;

    namespace {
        void rewriteLater(const fs::path &path, const std::string &contents) {
            const fs::file_time_type before = fs::last_write_time(path);
            writeFile(path, contents);
            fs::last_write_time(path, before + std::chrono::seconds(2));
        }

        FileWatch unthrottledWatchOf(const fs::path &path) {
            FileWatch watch;
            watch.setThrottle(std::chrono::milliseconds(0));
            watch.watch(path.string());

            return watch;
        }
    }

    TEST_CASE("file watch: an unchanged file reports nothing") {
        const TempDir dir("hot_reload");
        const fs::path bundle = dir / asset_names::kBundle;
        writeFile(bundle, "console.log('hi');");

        FileWatch watch = unthrottledWatchOf(bundle);

        CHECK_FALSE(watch.poll().has_value());
        CHECK_FALSE(watch.poll().has_value());
    }

    TEST_CASE("file watch: a file whose mtime moves is reported once") {
        const TempDir dir("hot_reload");
        const fs::path bundle = dir / asset_names::kBundle;
        writeFile(bundle, "v1");
        FileWatch watch = unthrottledWatchOf(bundle);
        REQUIRE_FALSE(watch.poll().has_value());

        rewriteLater(bundle, "v2");

        CHECK(watch.poll() == bundle.string());
        CHECK_FALSE(watch.poll().has_value());
    }

    TEST_CASE("file watch: a missing file is reported when it appears and again when it is removed") {
        const TempDir dir("hot_reload");
        const fs::path vars = dir / asset_names::kVars;
        FileWatch watch = unthrottledWatchOf(vars);

        CHECK_FALSE(watch.cachedMTime(vars.string()).has_value());
        CHECK_FALSE(watch.poll().has_value());

        writeFile(vars, "{}");
        CHECK(watch.poll() == vars.string());
        CHECK(watch.cachedMTime(vars.string()).has_value());

        std::error_code ec;
        fs::remove(vars, ec);
        REQUIRE(!ec);
        CHECK(watch.poll() == vars.string());
        CHECK_FALSE(watch.cachedMTime(vars.string()).has_value());
    }

    TEST_CASE("file watch: polls inside the throttle window skip the change until the throttle resets") {
        const TempDir dir("hot_reload");
        const fs::path bundle = dir / asset_names::kBundle;
        writeFile(bundle, "v1");
        FileWatch watch;
        watch.setThrottle(std::chrono::hours(1));
        watch.watch(bundle.string());
        REQUIRE_FALSE(watch.poll().has_value());

        rewriteLater(bundle, "v2");
        CHECK_FALSE(watch.poll().has_value());
        CHECK_FALSE(watch.poll().has_value());

        watch.resetThrottle();
        CHECK(watch.poll() == bundle.string());
    }

    TEST_CASE("file watch: watching the same path twice keeps one entry") {
        const TempDir dir("hot_reload");
        const fs::path bundle = dir / asset_names::kBundle;
        writeFile(bundle, "v1");

        FileWatch watch = unthrottledWatchOf(bundle);
        watch.watch(bundle.string());
        watch.watch(bundle.string());

        CHECK(watch.size() == 1);
    }

    TEST_CASE("file watch: a watch with no paths reports nothing") {
        FileWatch watch;
        watch.setThrottle(std::chrono::milliseconds(0));

        CHECK(watch.size() == 0);
        CHECK_FALSE(watch.poll().has_value());
    }

    TEST_CASE("file watch: only the changed path among many is reported") {
        const TempDir dir("hot_reload");
        const fs::path bundle = dir / asset_names::kBundle;
        const fs::path styles = dir / asset_names::kStyles;
        const fs::path vars = dir / asset_names::kVars;
        writeFile(bundle, "1");
        writeFile(styles, "{}");
        writeFile(vars, "{}");
        FileWatch watch = unthrottledWatchOf(bundle);
        watch.watch(styles.string());
        watch.watch(vars.string());
        REQUIRE_FALSE(watch.poll().has_value());

        rewriteLater(styles, "{\"x\":1}");

        CHECK(watch.poll() == styles.string());
        CHECK_FALSE(watch.poll().has_value());
    }
}
