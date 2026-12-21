#include "recording_atlas.h"

#include "render/backend/text/font_atlas.h"
#include "render/backend/text/glyph.h"
#include "render/backend/text/glyph_atlas_store.h"

#include <doctest/doctest.h>

#include <cstdint>

namespace creact::test {
    TEST_CASE("font atlas: flush before any font is loaded does nothing") {
        RecordingAtlas atlas;
        atlas.flush();
        CHECK(atlas.storageCalls == 0);
        CHECK(atlas.uploadCalls == 0);
    }

    TEST_SUITE_BEGIN("font-atlas");

    TEST_CASE("font atlas: storage is created once and an empty atlas uploads nothing") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        atlas.flush();
        CHECK(atlas.storageCalls == 1);
        CHECK(atlas.uploadCalls == 0);

        atlas.flush();
        CHECK(atlas.storageCalls == 1);
        CHECK(atlas.uploadCalls == 0);
    }

    TEST_CASE("font atlas: new storage uploads the rows that hold glyphs, not the whole atlas") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));
        REQUIRE(glyphOf(atlas, "", 24.0f, 400, U'A').valid);

        atlas.flush();
        CHECK(atlas.uploadCalls == 1);
        CHECK(atlas.uploadedPixels > 0);
        const int64_t side = atlas.store().page().size;
        CHECK(atlas.uploadedPixels < side * side / 8);
    }

    TEST_CASE("font atlas: storage starts at the alpha page's initial size") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));
        REQUIRE(glyphOf(atlas, "", 24.0f, 400, U'A').valid);

        atlas.flush();
        CHECK(atlas.lastStorageSize == kAlphaPage.initialSize);
        CHECK(atlas.lastUploadPage.size == kAlphaPage.initialSize);
    }

    TEST_CASE("font atlas: after the atlas grows, storage is recreated at the new size and the used area is uploaded") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));
        REQUIRE(glyphOf(atlas, "", 24.0f, 400, U'A').valid);
        atlas.flush();
        REQUIRE(atlas.storageCalls == 1);

        REQUIRE(overflowWithLargeGlyphs(atlas));
        atlas.flush();
        CHECK(atlas.storageCalls == 1);

        atlas.beginFrame();
        atlas.flush();
        CHECK(atlas.releaseCalls == 1);
        CHECK(atlas.storageCalls == 2);
        CHECK(atlas.lastStorageSize == kAlphaPage.initialSize * 2);
        CHECK(atlas.lastUploadPage.size == kAlphaPage.initialSize * 2);
        REQUIRE(atlas.lastUploadRects.size() == 1);
        CHECK(atlas.lastUploadRects.front().x == 0);
        CHECK(atlas.lastUploadRects.front().y == 0);
        CHECK(atlas.lastUploadRects.front().w == kAlphaPage.initialSize * 2);
        CHECK(atlas.lastUploadRects.front().h > 0);
    }

    TEST_CASE("font atlas: an overflow in the frame that grew the atlas still asks for another frame") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));
        REQUIRE(overflowWithLargeGlyphs(atlas));
        atlas.beginFrame();
        REQUIRE(atlas.store().page().size == kAlphaPage.initialSize * 2);

        REQUIRE(overflowWithLargeGlyphs(atlas));
        CHECK(atlas.wantsRetryFrame());
    }

    TEST_CASE("font atlas: rasterising a glyph marks the atlas dirty once") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        atlas.flush();
        const int uploadsBefore = atlas.uploadCalls;

        const Glyph g = glyphOf(atlas, "", 24.0f, 400, U'A');
        REQUIRE(g.valid);
        CHECK(g.w > 0);
        CHECK(g.h > 0);
        CHECK(g.advance > 0.0f);

        atlas.flush();
        CHECK(atlas.uploadCalls == uploadsBefore + 1);

        atlas.flush();
        CHECK(atlas.uploadCalls == uploadsBefore + 1);
    }

    TEST_CASE("font atlas: failing storage never uploads") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        atlas.storageFails = true;
        glyphOf(atlas, "", 16.0f, 400, U'X');
        atlas.flush();
        CHECK(atlas.uploadCalls == 0);
        CHECK(atlas.storageCalls >= 1);
    }

    TEST_CASE("font atlas: unloading releases storage and forgets the fonts") {
        RecordingAtlas atlas;
        REQUIRE(withFonts(atlas));

        glyphOf(atlas, "", 16.0f, 400, U'Q');
        atlas.flush();
        atlas.unloadFonts();

        CHECK(atlas.releaseCalls == 1);
        CHECK_FALSE(atlas.hasFonts());

        const int uploadsBefore = atlas.uploadCalls;
        atlas.flush();
        CHECK(atlas.uploadCalls == uploadsBefore);
    }

    TEST_SUITE_END();
}
