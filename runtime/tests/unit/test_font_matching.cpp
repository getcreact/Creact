#include "render/backend/text/font_match.h"

#include <doctest/doctest.h>

#include <cstddef>
#include <vector>

namespace creact::test {
    namespace {
        std::vector<FaceDescriptor> weights(const std::vector<int> &list) {
            std::vector<FaceDescriptor> out;
            for (const int w: list) out.push_back(FaceDescriptor{w, w, FontSlant::Normal});

            return out;
        }

        int chosenWeight(const std::vector<FaceDescriptor> &faces, int desired) {
            const size_t i = matchFontDescriptor(faces, desired, FontSlant::Normal);
            REQUIRE(i < faces.size());

            return faces[i].weightMin;
        }

        FontSlant chosenStyle(const std::vector<FaceDescriptor> &faces, FontSlant desired) {
            const size_t i = matchFontDescriptor(faces, 400, desired);
            REQUIRE(i < faces.size());

            return faces[i].style;
        }
    }

    TEST_CASE("font matching: weights follow the CSS Fonts 4 order") {
        struct Row {
            int desired;
            std::vector<int> available;
            int expected;
        };
        const Row rows[] = {
            {400, {300, 400, 500, 700}, 400}, {450, {300, 400, 500, 700}, 500}, {450, {300, 600}, 300},
            {500, {400, 600}, 400},           {400, {500, 600}, 500},           {400, {300, 600}, 300},
            {400, {600, 700}, 600},           {600, {300, 400, 500, 700}, 700}, {600, {300, 400}, 400},
            {700, {100, 900}, 900},           {900, {400, 700}, 700},           {300, {100, 200, 400}, 200},
            {300, {400, 500}, 400},           {100, {400, 700}, 400},           {350, {300, 400}, 300},
            {800, {350, 600, 900}, 900},
        };
        for (const Row &row: rows) {
            CAPTURE(row.desired);
            CHECK(chosenWeight(weights(row.available), row.desired) == row.expected);
        }
    }

    TEST_CASE("font matching: an empty face list answers with index zero") {
        CHECK(matchFontDescriptor({}, 400, FontSlant::Normal) == 0);
    }

    TEST_CASE("font matching: a weight range answers with its nearest weight") {
        const std::vector<FaceDescriptor> wideAndBold = {{100, 900, FontSlant::Normal}, {700, 700, FontSlant::Normal}};
        CHECK(matchFontDescriptor(wideAndBold, 650, FontSlant::Normal) == 0);

        const std::vector<FaceDescriptor> twoRanges = {{300, 500, FontSlant::Normal}, {600, 800, FontSlant::Normal}};
        CHECK(matchFontDescriptor(twoRanges, 550, FontSlant::Normal) == 1);
        CHECK(matchFontDescriptor(twoRanges, 450, FontSlant::Normal) == 0);
    }

    TEST_CASE("font matching: style narrows before weight") {
        using S = FontSlant;
        CHECK(chosenStyle({{400, 400, S::Normal}, {400, 400, S::Oblique}}, S::Italic) == S::Oblique);
        CHECK(chosenStyle({{400, 400, S::Normal}, {400, 400, S::Italic}}, S::Oblique) == S::Italic);
        CHECK(chosenStyle({{400, 400, S::Italic}, {400, 400, S::Oblique}}, S::Normal) == S::Oblique);
        CHECK(chosenStyle({{400, 400, S::Italic}}, S::Normal) == S::Italic);
        CHECK(chosenStyle({{400, 400, S::Normal}}, S::Italic) == S::Normal);

        const std::vector<FaceDescriptor> faces = {{700, 700, S::Normal}, {300, 300, S::Italic}};
        CHECK(matchFontDescriptor(faces, 700, S::Italic) == 1);
    }
}
