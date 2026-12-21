#include <doctest/doctest.h>

#include "layout_fixture.h"
#include "module_fixture.h"

#include "host/host_tree.h"
#include "render/backend/draw/draw_list.h"

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        std::string propsWithMarkup(const std::string &layout, const std::string &markup) {
            return "{" + layout + ",\"markup\":\"" + markup + "\"}";
        }
    }

    TEST_CASE("svg layout: an auto height follows the viewBox aspect ratio") {
        LayoutTree t;
        PrimitiveNode *svg = t.add(t.root, propsWithMarkup("\"width\":200", "<svg viewBox='0 0 100 50'></svg>"),
                                   PrimitiveType::Svg);
        PrimitiveNode *free = t.add(
            t.root, propsWithMarkup("\"alignSelf\":\"flex-start\"", "<svg width='30' height='10'></svg>"),
            PrimitiveType::Svg);
        t.settle();

        CHECK(svg->layout.w == doctest::Approx(200.0f));
        CHECK(svg->layout.h == doctest::Approx(100.0f));
        CHECK(free->layout.w == doctest::Approx(30.0f));
        CHECK(free->layout.h == doctest::Approx(10.0f));

        t.props(svg, propsWithMarkup("\"width\":200", "<svg viewBox='0 0 100 25'></svg>"));
        t.settle();
        CHECK(svg->layout.h == doctest::Approx(50.0f));
    }

    TEST_CASE("svg layout: a markup prop only bumps the revision when the text changes") {
        LayoutTree t;
        PrimitiveNode *svg = t.add(t.root, propsWithMarkup("\"width\":10", "<svg viewBox='0 0 1 1'/>"),
                                   PrimitiveType::Svg);
        const uint32_t first = svg->editMedia().svg.revision;
        t.props(svg, propsWithMarkup("\"width\":20", "<svg viewBox='0 0 1 1'/>"));
        CHECK(svg->media().svg.revision == first);
        t.props(svg, propsWithMarkup("\"width\":20", "<svg viewBox='0 0 2 1'/>"));
        CHECK(svg->media().svg.revision == first + 1);
        t.props(svg, R"({"markup":null})");
        CHECK(svg->media().svg.markup.empty());
        CHECK(svg->media().svg.revision == first + 2);
    }

    TEST_CASE("svg draw: a rasterized svg draws as an image quad, an unrasterized one draws nothing") {
        PrimitiveNode node;
        node.type = PrimitiveType::Svg;
        node.layout.w = 16;
        node.layout.h = 8;

        std::vector<std::string> asked;
        const DrawList::TextureResolver resolver = [&](std::string_view asset) -> void * {
            asked.emplace_back(asset);

            return reinterpret_cast<void *>(uintptr_t(0x10));
        };

        DrawList list;
        list.build(&node, resolver, nullptr, 1.0f);
        CHECK(list.images().empty());
        CHECK(asked.empty());

        node.editMedia().svg.asset = "creact:svg/test";
        list.build(&node, resolver, nullptr, 1.0f);
        REQUIRE(list.images().size() == 1);
        CHECK(list.images()[0].w == doctest::Approx(16.0f));
        CHECK(list.images()[0].h == doctest::Approx(8.0f));
        REQUIRE(asked.size() == 1);
        CHECK(asked[0] == "creact:svg/test");
    }

    TEST_CASE("svg host tree: svg primitives are tracked from create to destroy") {
        creact::HostTree tree;
        installBrowserLayout(tree.layout());
        tree.createRoot();
        const std::string props = R"({"width":8,"height":8,"markup":"<svg viewBox='0 0 1 1'/>"})";
        const uint32_t svg = tree.createPrimitive("svg", props.c_str(), props.size());
        const uint32_t box = tree.createPrimitive("box", "", 0);
        tree.setRoot(box);
        tree.appendChild(box, svg);
        CHECK(tree.trackers().svgRasters().trackedCount() == 1);

        tree.destroyPrimitive(box);
        CHECK(tree.trackers().svgRasters().trackedCount() == 0);
        tree.destroyAll();
    }
}
