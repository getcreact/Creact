#include "paint_draw_fixture.h"

#include "render/backend/draw/draw_list.h"
#include "render/backend/draw/draw_target.h"
#include "render/backend/draw/draw_types.h"
#include "render/primitive_node.h"
#include "render/style/gradient/gradient_parser.h"
#include "render/style/gradient/gradient_resolve.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <span>

namespace creact::test {
    namespace {
        bool drawsBoxWithGradient(const DrawList &list, int gradient) {
            const std::span<const DrawCmd> commands = list.commands();

            return std::any_of(commands.begin(), commands.end(), [gradient](const DrawCmd &c) {
                return c.kind == DrawKind::Box && c.gradient == gradient;
            });
        }
    }

    TEST_CASE("paint gradients: more than four stops use a gradient table on their own box command") {
        PaintDrawFixture f;
        f.box(R"J({"width":100,"height":50,"backgroundImage":)J"
              R"J("linear-gradient(90deg, #ff0000, #ffff00, #00ff00, #00ffff, #0000ff, #ff00ff)"})J");
        f.settle();
        const DrawList list = f.draw();
        REQUIRE(list.gradients().size() == 1);
        CHECK(list.gradients()[0].info[0] == 6.0f);
        CHECK(list.gradients()[0].offsets[1][0] == doctest::Approx(0.8f));
        REQUIRE(list.boxes().size() == 1);
        CHECK(list.boxes()[0].gradStopCount == 6.0f);
        CHECK(drawsBoxWithGradient(list, 0));

        DrawFeatures noTable;
        noTable.uniformGradients = false;
        const DrawList fitted = f.draw(noTable);
        CHECK(fitted.gradients().empty());
        REQUIRE(fitted.boxes().size() == 1);
        CHECK(fitted.boxes()[0].gradStopCount == 4.0f);
    }

    TEST_CASE("paint gradients: repeating gradients with px stops toward a corner resolve per box") {
        const GradientSpec g =
            parseGradient("repeating-linear-gradient(to bottom right, #000000 0px, #ffffff 10px)").value();
        CHECK(g.repeating);
        CHECK(g.cornerX == 1);
        CHECK(g.cornerY == 1);
        const ResolvedGradient r = resolveGradient(g, 200.0f, 100.0f);
        CHECK(r.repeating);
        const float len = std::fabs(200.0f * 100.0f / std::hypot(200.0f, 100.0f)) * 2.0f;
        CHECK(r.offsets[1] == doctest::Approx(10.0f / len).epsilon(0.01));
        CHECK(r.dir[0] * len == doctest::Approx(100.0f / std::hypot(200.0f, 100.0f)).epsilon(0.01));
    }

    TEST_CASE("paint gradients: a conic gradient keeps its start angle, centre and angle stops") {
        const GradientSpec g =
            parseGradient("conic-gradient(from 90deg at 25% 50%, #ff0000, #0000ff 180deg, #ff0000)").value();
        CHECK(g.mode == GradientMode::Conic);
        const ResolvedGradient r = resolveGradient(g, 100.0f, 100.0f);
        CHECK(r.startAngle == doctest::Approx(std::numbers::pi_v<float> / 2.0f));
        CHECK(r.center[0] == doctest::Approx(-25.0f));
        CHECK(r.offsets[1] == doctest::Approx(0.5f));
    }

    TEST_CASE("paint gradients: a closest-side circle takes its radius from the nearest edge") {
        const GradientSpec g =
            parseGradient("radial-gradient(circle closest-side at 30px 50%, #000000, #ffffff)").value();
        const ResolvedGradient r = resolveGradient(g, 200.0f, 100.0f);
        CHECK(r.invRadius[0] == doctest::Approx(1.0f / 30.0f));
    }

    TEST_CASE("paint gradients: a stop with two positions makes two stops and a colour hint is not supported") {
        const GradientSpec g = parseGradient("linear-gradient(#000000 10% 20%, #ffffff)").value();
        CHECK(g.stopCount == 3);
        CHECK_FALSE(parseGradient("linear-gradient(#000000, 30%, #ffffff)"));
    }

    TEST_CASE("paint gradients: background-color shows under a gradient set by background-image") {
        PaintDrawFixture f;
        PrimitiveNode *n = f.box(
            R"J({"width":10,"height":10,"backgroundImage":"linear-gradient(#ff000080, #0000ff80)",)J"
            R"J("backgroundColor":"#00ff00"})J");
        CHECK(n->paint.decor().backgroundGradient.valid());
        CHECK(n->paint.background.g == doctest::Approx(1.0f));
    }
}
