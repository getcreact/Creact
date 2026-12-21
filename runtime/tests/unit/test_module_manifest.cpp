#include "creact/modules/browser_layout.hpp"
#include "layout_fixture.h"
#include "modules/installed_modules.h"
#include "modules/module.h"
#include "modules/module_manifest.h"
#include "modules/module_selection.h"
#include "render/svg/svg_raster_cache.h"
#include "string_search.h"

#include <doctest/doctest.h>

#include <string>
#include <vector>

namespace creact::test {
    namespace {
        int countedInstalls = 0;

        void countInstall(creact::ModuleHooks &) {
            ++countedInstalls;
        }

        constexpr creact_module kCountingModule{"counting", &countInstall};
    }

    TEST_CASE("module manifest: a manifest lists module names under a version") {
        const char *json = R"({"version":1,"modules":["browser-layout","svg-raster"]})";
        std::string error;
        const auto manifest = creact::parseModuleManifest(json, &error);
        REQUIRE(manifest);
        CHECK(manifest->modules == std::vector<std::string>{"browser-layout", "svg-raster"});
        CHECK(error.empty());
    }

    TEST_CASE("module manifest: a malformed manifest says what is wrong with it") {
        std::string error;
        CHECK_FALSE(creact::parseModuleManifest("[1, 2", &error));
        CHECK(contains(error, "creact-modules.json is not a JSON object"));

        CHECK_FALSE(creact::parseModuleManifest(R"({"modules":[]})", &error));
        CHECK(contains(error, "no numeric \"version\""));

        CHECK_FALSE(creact::parseModuleManifest(R"({"version":2,"modules":[]})", &error));
        CHECK(contains(error, "reads version 1"));

        CHECK_FALSE(creact::parseModuleManifest(R"({"version":1,"modules":"browser-layout"})", &error));
        CHECK(contains(error, "no \"modules\" array"));

        CHECK_FALSE(creact::parseModuleManifest(R"({"version":1,"modules":["browser-layout", 3]})", &error));
        CHECK(contains(error, "not a module name"));

        CHECK_FALSE(creact::parseModuleManifest(R"({"version":1,"modules":[""]})", &error));
        CHECK(contains(error, "not a module name"));
    }

    TEST_CASE("module manifest: a module name maps to its CMake target, C function and C++ function") {
        CHECK(creact::moduleTargetName("browser-layout") == "creact_module_browser_layout");
        CHECK(creact::moduleTargetName("svg-raster") == "creact_module_svg_raster");
        CHECK(creact::moduleCxxFunctionName("browser-layout") == "creact::browserLayout");
        CHECK(creact::moduleCxxFunctionName("svg-raster") == "creact::svgRaster");
        CHECK(creact::moduleCxxFunctionName("gif") == "creact::gif");
    }

    TEST_CASE("module manifest: the manifest picks from the offered modules and names what is missing") {
        const std::vector<creact::Module> offered{creact::browserLayout()};
        std::vector<creact::Module> picked;
        std::string error;

        CHECK(creact::pickFromManifest({.modules = {"browser-layout"}}, offered, creact::ModuleSpelling::Cxx, picked,
                                       &error));
        CHECK(picked == offered);

        CHECK_FALSE(creact::pickFromManifest({.modules = {"svg-raster"}}, offered, creact::ModuleSpelling::Cxx, picked,
                                             &error));
        CHECK(contains(error, R"(asks for "svg-raster", which this host does not offer)"));
        CHECK(contains(error, "link creact::module_svg_raster and add creact::svgRaster() from "
                              "creact/modules/svg_raster.hpp to Host::CreateInfo::availableModules"));
        CHECK_FALSE(contains(error, "creact_module_svg_raster()"));

        CHECK_FALSE(
            creact::pickFromManifest({.modules = {"svg-raster"}}, offered, creact::ModuleSpelling::C, picked, &error));
        CHECK(contains(error, "link creact_module_svg_raster and add creact_module_svg_raster() from "
                              "creact/modules/svg_raster.h to creact_host_create_info.available_modules"));
    }

    TEST_CASE("module manifest: a module installs once however often it is named") {
        LayoutTree tree(0, TreeLayout::Native);
        creact::SvgRasterCache svgRasters;
        creact::ModuleHooks hooks{tree.layout, svgRasters};
        creact::InstalledModules installed;
        countedInstalls = 0;

        CHECK(installed.install(creact::Module(&kCountingModule), hooks));
        CHECK_FALSE(installed.install(creact::Module(&kCountingModule), hooks));
        CHECK(countedInstalls == 1);
        CHECK(installed.has("counting"));
        CHECK_FALSE(installed.has("browser-layout"));
    }
}
