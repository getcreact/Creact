#include <doctest/doctest.h>

#include "render/affine.h"
#include "render/backend/draw/draw_instances.h"
#include "render/backend/draw/instance_bounds.h"

#include <cmath>
#include <limits>
#include <optional>

namespace creact::test {
    namespace {
        Affine2D rotation(float radians) {
            const float cs = std::cos(radians);
            const float sn = std::sin(radians);

            return Affine2D{cs, sn, -sn, cs, 0.0f, 0.0f};
        }

        Affine2D scaling(float sx, float sy) {
            return Affine2D{sx, 0.0f, 0.0f, sy, 0.0f, 0.0f};
        }

        void checkPoint(Point2D p, float x, float y) {
            CHECK(p.x == doctest::Approx(x));
            CHECK(p.y == doctest::Approx(y));
        }

        void checkBounds(const AffineBounds &b, float x0, float y0, float x1, float y1) {
            CHECK(b.x0 == doctest::Approx(x0));
            CHECK(b.y0 == doctest::Approx(y0));
            CHECK(b.x1 == doctest::Approx(x1));
            CHECK(b.y1 == doctest::Approx(y1));
        }
    }

    TEST_CASE("affine: composition applies the right-hand matrix first") {
        const Affine2D move = Affine2D::translation(10.0f, 5.0f);
        const Affine2D scale = scaling(2.0f, 3.0f);

        checkPoint((move * scale).apply(1.0f, 1.0f), 12.0f, 8.0f);
        checkPoint((scale * move).apply(1.0f, 1.0f), 22.0f, 18.0f);
        CHECK(move * Affine2D::identity() == move);
    }

    TEST_CASE("affine: the inverse undoes the matrix") {
        const Affine2D m = Affine2D::translation(7.0f, -3.0f) * rotation(0.5f) * scaling(2.0f, 0.5f);
        const std::optional<Affine2D> inverse = m.inverse();
        REQUIRE(inverse);

        const Point2D there = m.apply(4.0f, 9.0f);
        checkPoint(inverse->apply(there.x, there.y), 4.0f, 9.0f);
        checkPoint((m * *inverse).apply(1.0f, 2.0f), 1.0f, 2.0f);
    }

    TEST_CASE("affine: a flat or non-finite matrix has no inverse") {
        CHECK_FALSE(scaling(0.0f, 1.0f).invertible());
        CHECK_FALSE(scaling(0.0f, 1.0f).inverse());
        CHECK_FALSE(Affine2D{1.0f, 2.0f, 2.0f, 4.0f, 0.0f, 0.0f}.inverse());
        CHECK_FALSE(scaling(std::numeric_limits<float>::infinity(), 1.0f).inverse());
        CHECK_FALSE(scaling(std::numeric_limits<float>::quiet_NaN(), 1.0f).inverse());
        CHECK(Affine2D::identity().inverse() == Affine2D::identity());
    }

    TEST_CASE("affine: matrices know if they are identity, translation or axis-aligned") {
        CHECK(Affine2D::identity().isIdentity());
        CHECK(Affine2D::translation(1.0f, 0.0f).isTranslation());
        CHECK_FALSE(Affine2D::translation(1.0f, 0.0f).isIdentity());
        CHECK(scaling(2.0f, 3.0f).isAxisAligned());
        CHECK_FALSE(scaling(2.0f, 3.0f).isTranslation());
        CHECK_FALSE(rotation(0.3f).isAxisAligned());
    }

    TEST_CASE("affine: rotation keeps the scale and the determinant") {
        const Affine2D m = rotation(1.0f) * scaling(2.0f, 3.0f);
        CHECK(m.scaleX() == doctest::Approx(2.0f));
        CHECK(m.scaleY() == doctest::Approx(3.0f));
        CHECK(m.determinant() == doctest::Approx(6.0f));
    }

    TEST_CASE("affine: transformed bounds cover every corner") {
        checkBounds(creact::transformedBounds(Affine2D::translation(5.0f, 6.0f), 1.0f, 2.0f, 10.0f, 4.0f), 6.0f, 8.0f,
                    16.0f, 12.0f);

        const float quarterTurn = std::acos(-1.0f) / 2.0f;
        checkBounds(creact::transformedBounds(rotation(quarterTurn), 0.0f, 0.0f, 10.0f, 4.0f), -4.0f, 0.0f, 0.0f,
                    10.0f);

        const float halfDiagonal = 5.0f * std::sqrt(2.0f);
        const Affine2D aroundCentre = Affine2D::translation(5.0f, 5.0f) * rotation(quarterTurn / 2.0f) *
                                      Affine2D::translation(-5.0f, -5.0f);
        checkBounds(creact::transformedBounds(aroundCentre, 0.0f, 0.0f, 10.0f, 10.0f), 5.0f - halfDiagonal,
                    5.0f - halfDiagonal, 5.0f + halfDiagonal, 5.0f + halfDiagonal);
    }

    TEST_CASE("affine: bounds unite, intersect and know when they are empty") {
        const AffineBounds left{0.0f, 0.0f, 10.0f, 10.0f};
        const AffineBounds right{5.0f, 5.0f, 20.0f, 8.0f};

        checkBounds(creact::unite(left, right), 0.0f, 0.0f, 20.0f, 10.0f);
        checkBounds(creact::intersect(left, right), 5.0f, 5.0f, 10.0f, 8.0f);
        CHECK_FALSE(left.empty());
        CHECK(creact::intersect(left, AffineBounds{20.0f, 20.0f, 30.0f, 30.0f}).empty());
        CHECK(AffineBounds{}.empty());
    }

    TEST_CASE("affine: instances keep their transform and report screen bounds") {
        creact::TextInstance text{};
        text.x = 10.0f;
        text.y = 20.0f;
        text.w = 30.0f;
        text.h = 40.0f;
        CHECK(creact::instanceTransform(text).isIdentity());

        const Affine2D m = Affine2D::translation(1.0f, 2.0f) * rotation(0.25f);
        creact::setInstanceTransform(text, m);
        CHECK(creact::instanceTransform(text) == m);

        creact::ImageInstance image{};
        image.w = 8.0f;
        image.h = 4.0f;
        creact::setInstanceTransform(image, Affine2D::translation(3.0f, 3.0f));
        checkBounds(creact::instanceScreenBounds(image), 3.0f, 3.0f, 11.0f, 7.0f);

        creact::TextInstance blurred{};
        blurred.w = 10.0f;
        blurred.h = 10.0f;
        blurred.blur = 2.0f;
        checkBounds(creact::instanceScreenBounds(blurred), -3.0f, -3.0f, 13.0f, 13.0f);
    }
}
