#include "font_test_support.h"

#include "render/backend/text/font_catalog.h"
#include "render/backend/text/font_resolver.h"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <vector>

namespace creact::test {
    TEST_CASE("font catalog: loaded faces are found by name and family, and the first becomes the default") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        assets.put("fonts/Brand.ttf", syntheticFont({.family = "Brand Sans"}));
        FontCatalog catalog;
        catalog.loadAssetFonts(assets);

        REQUIRE_FALSE(catalog.empty());
        CHECK(catalog.faceCount() == 2);
        REQUIRE(catalog.defaultFace() != nullptr);
        CHECK(catalog.defaultFace()->name == FontCatalog::kDefaultFontName);

        const std::optional<std::vector<StackEntry>> byFamily = catalog.loadedFamilyFaces("brand sans", 400,
                                                                                          FontSlant::Normal);
        REQUIRE(byFamily);
        REQUIRE(byFamily->size() == 1);
        CHECK(byFamily->front().face->name == "brand");
        CHECK_FALSE(catalog.loadedFamilyFaces("no such family", 400, FontSlant::Normal));

        catalog.clear();
        CHECK(catalog.empty());
        CHECK(catalog.defaultFace() == nullptr);
    }

    TEST_CASE("font resolver: stacks resolve through the catalog and follow it after an invalidate") {
        FontMemoryAssets assets;
        putDefaultFace(assets);
        FontCatalog catalog;
        catalog.loadAssetFonts(assets);
        FontResolver resolver(catalog);

        FontStack *before = resolver.stack("Brand", 400, FontSlant::Normal);
        REQUIRE(before != nullptr);
        CHECK(before->primary == catalog.defaultFace());
        CHECK(resolver.stack("Brand", 400, FontSlant::Normal) == before);

        assets.put("fonts/Brand.ttf", syntheticFont({.family = "Brand Sans"}));
        REQUIRE(catalog.load(assets, "fonts/Brand.ttf", "brand"));
        CHECK(resolver.stack("Brand", 400, FontSlant::Normal) == before);

        resolver.invalidate();
        FontStack *after = resolver.stack("Brand", 400, FontSlant::Normal);
        REQUIRE(after != nullptr);
        CHECK(after != before);
        CHECK(after->primary->name == "brand");
        CHECK(resolver.glyphFor(after, U'A').face == after->primary);
    }

    TEST_CASE("font resolver: no stack exists before the catalog has a default face") {
        FontCatalog catalog;
        FontResolver resolver(catalog);
        CHECK(resolver.stack("", 400, FontSlant::Normal) == nullptr);
        CHECK(resolver.glyphFor(nullptr, U'A').face == nullptr);
    }
}
