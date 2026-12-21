#include <doctest/doctest.h>

#include "shader_files.h"

#include "render/backend/draw/draw_instances.h"
#include "render/backend/draw/shadow_blur.h"
#include "render/backend/shadow_geometry.h"

#include <regex>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        std::string shaderNumber(float value) {
            std::string text = std::to_string(value);
            text.erase(text.find_last_not_of('0') + 1);
            if (text.ends_with('.')) text += '0';

            return text;
        }

        template<typename Instance>
        void checkInstanceInputs(const std::string &stem) {
            INFO(stem);
            const size_t attributes = instanceAttributeCount<Instance>();
            CHECK(occurrences(shaderSource(stem + ".vert.glsl"), " in vec4 inst") == attributes);
            CHECK(occurrences(shaderSource(stem + ".vert.hlsl"), "float4 inst") == attributes);
        }

        std::vector<std::string> vertexInputSemantics(const std::string &stem) {
            const std::string source = shaderSource(stem + ".vert.hlsl");
            const size_t begin = source.find("struct VSIn {");
            const size_t end = source.find("};", begin);
            const std::string body = source.substr(begin, end - begin);
            const std::regex field(R"(:\s*(\w+);)");

            std::vector<std::string> semantics;
            for (auto it = std::sregex_iterator(body.begin(), body.end(), field); it != std::sregex_iterator(); ++it) {
                semantics.push_back((*it)[1]);
            }

            return semantics;
        }
    }

    TEST_CASE("shader contract: vertex shaders read every instance attribute") {
        checkInstanceInputs<creact::BoxInstance>("box");
        checkInstanceInputs<creact::TextInstance>("text");
        checkInstanceInputs<creact::ImageInstance>("image");
    }

    TEST_CASE("shader contract: HLSL vertex inputs use SDL's TEXCOORD<location> semantics in field order") {
        for (const std::string stem: {"box", "text", "image"}) {
            INFO(stem);
            const std::vector<std::string> semantics = vertexInputSemantics(stem);
            REQUIRE_FALSE(semantics.empty());
            for (size_t location = 0; location < semantics.size(); ++location) {
                CHECK(semantics[location] == "TEXCOORD" + std::to_string(location));
            }
        }
    }

    TEST_CASE("shader contract: the box shaders take one color per gradient stop") {
        for (const char *file: {"box.vert.glsl", "box.vert.hlsl"}) {
            INFO(file);
            CHECK(occurrences(shaderSource(file), "instGradColor") == 2 * creact::kInstanceGradientStops);
        }
    }

    TEST_CASE("shader contract: the blur kernel has as many taps as the blur schedule reaches") {
        for (const char *file: {"blur.frag.glsl", "blur.frag.hlsl"}) {
            INFO(file);
            CHECK(occurrences(shaderSource(file), "const float kW") == size_t(creact::kBlurKernelHalfTaps) + 1);
        }
    }

    TEST_CASE("shader contract: shaders switch to soft shadows at the same blur as the draw list") {
        const std::string soft = "blur > " + shaderNumber(creact::kSharpShadowBlur);
        const std::string sharp = "blur <= " + shaderNumber(creact::kSharpShadowBlur);
        CHECK(occurrences(shaderSource("box.frag.glsl"), soft) == 1);
        CHECK(occurrences(shaderSource("text.frag.glsl"), sharp) == 1);

        CHECK(occurrences(shaderSource("box.frag.hlsl"), soft) == 1);
        CHECK(occurrences(shaderSource("text.frag.hlsl"), sharp) == 1);
    }
}
