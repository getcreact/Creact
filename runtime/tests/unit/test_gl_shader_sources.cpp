#include "render/backend/gl/embedded_shaders.h"
#include "render/backend/gl/glsl_adapter.h"
#include "render/backend/gl/shader_sources.h"
#include "shader_files.h"

#include <doctest/doctest.h>

#include <iterator>
#include <string>
#include <string_view>

namespace creact::test {
    using creact::glsl::adaptForGl;
    using creact::glsl::Stage;

    namespace {
        constexpr const char *kPrefix = "#version 330 core\n";
        constexpr const char *kStems[] = {"box", "text", "image"};
        constexpr const char *kGlOnlyStems[] = {"effect"};

        constexpr std::string_view kGlslReservedWords[] = {
            "common",   "partition", "active", "asm",    "class",    "union",     "enum",   "typedef",  "template",
            "this",     "packed",    "goto",   "inline", "noinline", "volatile",  "public", "static",   "extern",
            "external", "interface", "long",   "short",  "double",   "half",      "fixed",  "unsigned", "superp",
            "input",    "output",    "filter", "sizeof", "cast",     "namespace", "using",  "resource",
        };

        bool isNameChar(char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        }

        bool usesWord(std::string_view source, std::string_view word) {
            for (size_t at = source.find(word); at != std::string_view::npos; at = source.find(word, at + 1)) {
                const size_t end = at + word.size();
                const bool startsWord = at == 0 || !isNameChar(source[at - 1]);
                const bool endsWord = end == source.size() || !isNameChar(source[end]);
                if (startsWord && endsWord) return true;
            }

            return false;
        }

        Stage stageOf(const std::string &name) {
            return name.ends_with(".vert") ? Stage::Vertex : Stage::Fragment;
        }
    }

    TEST_CASE("GL shader sources: the embedded sources are the canonical shader files") {
        size_t count = 0;
        for (const creact::glsl::ShaderFile &file: creact::glsl::embeddedShaderFiles()) {
            INFO(file.name);
            CHECK(std::string(file.source) == shaderSource(std::string(file.name) + ".glsl"));
            ++count;
        }

        CHECK(count == 2 * (std::size(kStems) + std::size(kGlOnlyStems)));
    }

    TEST_CASE("GL shader sources: the adapter rewrites Vulkan-only declarations for GL") {
        const std::string vertex = "#version 450\n"
                                   "layout(location = 0) in vec2 corner;\n"
                                   "layout(set = 1, binding = 0) uniform Globals {\n"
                                   "    vec2 uViewport;\n"
                                   "    vec2 _pad;\n"
                                   "} G;\n"
                                   "layout(location = 0) out vec4 vColor;\n"
                                   "void main() { gl_Position = vec4(corner / G.uViewport, 0.0, 1.0); }\n";
        CHECK(adaptForGl(vertex, Stage::Vertex, kPrefix) ==
              "#version 330 core\n"
              "layout(location = 0) in vec2 corner;\n"
              "uniform vec2 uViewport;\n"
              "uniform vec2 _pad;\n"
              "out vec4 vColor;\n"
              "void main() { gl_Position = vec4(corner / uViewport, 0.0, 1.0); }\n");

        const std::string fragment = "#version 450\n"
                                     "layout(set = 2, binding = 0) uniform sampler2D uImage;\n"
                                     "layout(location = 0) in vec4 vColor;\n"
                                     "layout(location = 0) out vec4 outColor;\n";
        CHECK(adaptForGl(fragment, Stage::Fragment, kPrefix) == "#version 330 core\n"
                                                                "uniform sampler2D uImage;\n"
                                                                "in vec4 vColor;\n"
                                                                "layout(location = 0) out vec4 outColor;\n");
    }

    TEST_CASE("GL shader sources: a flat varying keeps its interpolation qualifier and loses its location") {
        CHECK(adaptForGl("#version 450\nlayout(location = 2)  flat out vec4 vFill;\n", Stage::Vertex, kPrefix) ==
              "#version 330 core\nflat out vec4 vFill;\n");
        CHECK(adaptForGl("#version 450\nlayout(location = 2) flat in vec4 vFill;\n", Stage::Fragment, kPrefix) ==
              "#version 330 core\nflat in vec4 vFill;\n");
    }

    TEST_CASE("GL shader sources: every program is free of Vulkan-only qualifiers") {
        for (const creact::glsl::ProgramSource &program:
             {creact::glsl::boxProgram(), creact::glsl::textProgram(), creact::glsl::imageProgram()}) {
            for (const std::string *source: {&program.vertex, &program.fragment}) {
                CHECK(source->starts_with("#version"));
                CHECK(occurrences(*source, "#version") == 1);
                CHECK(occurrences(*source, "set =") == 0);
                CHECK(occurrences(*source, "binding") == 0);
                CHECK(occurrences(*source, "G.") == 0);
                CHECK(occurrences(*source, "void main()") == 1);
            }

            CHECK(occurrences(program.vertex, "uniform vec2 uViewport;") == 1);
            CHECK(occurrences(program.vertex, ") out ") == 0);
            CHECK(occurrences(program.vertex, ") flat out ") == 0);
            CHECK(occurrences(program.fragment, ") in ") == 0);
            CHECK(occurrences(program.fragment, ") flat in ") == 0);
        }
    }

    TEST_CASE("GL shader sources: no source uses a GLSL reserved word as a name") {
        for (const creact::glsl::ShaderFile &file: creact::glsl::embeddedShaderFiles()) {
            for (const std::string_view word: kGlslReservedWords) {
                INFO(std::string(file.name) << ": " << std::string(word));
                CHECK_FALSE(usesWord(file.source, word));
            }
        }
    }

    TEST_CASE("GL shader sources: the effect program adapts gl_VertexIndex and drops Vulkan qualifiers") {
        const creact::glsl::ProgramSource effect = creact::glsl::effectProgram();
        CHECK(effect.vertex.find("gl_VertexID") != std::string::npos);
        CHECK(effect.vertex.find("gl_VertexIndex") == std::string::npos);
        CHECK(effect.fragment.find("binding") == std::string::npos);
        CHECK(effect.fragment.find("E.") == std::string::npos);
        CHECK(effect.fragment.find("uniform vec4 uMatrix[5];") != std::string::npos);
        CHECK(adaptForGl("int a = gl_VertexIndexed + gl_VertexIndex;\n", Stage::Vertex, "") ==
              "int a = gl_VertexIndexed + gl_VertexID;\n");
    }
}
