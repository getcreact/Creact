#include "render/backend/gl/glsl_adapter.h"

#include <utility>
#include <vector>

namespace creact::glsl {
    namespace {
        constexpr std::string_view kLayout = "layout(";
        constexpr std::string_view kBlanks = " \t";

        std::string_view trimmed(std::string_view s) {
            const size_t first = s.find_first_not_of(kBlanks);
            if (first == std::string_view::npos) return {};

            return s.substr(first, s.find_last_not_of(kBlanks) - first + 1);
        }

        std::string_view firstWord(std::string_view s) {
            return s.substr(0, s.find_first_of(kBlanks));
        }

        bool isIdentifierChar(char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        }

        bool isInterpolation(std::string_view word) {
            return word == "flat" || word == "smooth" || word == "noperspective";
        }

        std::string_view storageWord(std::string_view declaration) {
            const std::string_view word = firstWord(declaration);
            if (!isInterpolation(word)) return word;

            return firstWord(trimmed(declaration.substr(word.size())));
        }

        bool isVarying(std::string_view storage, Stage stage) {
            return stage == Stage::Vertex ? storage == "out" : storage == "in";
        }

        bool keepsQualifier(std::string_view qualifier, bool varying) {
            const std::string_view name = trimmed(qualifier.substr(0, qualifier.find('=')));
            if (name == "set" || name == "binding") return false;

            return !(varying && name == "location");
        }

        std::string glQualifiers(std::string_view qualifiers, bool varying) {
            std::string kept;
            while (!qualifiers.empty()) {
                const size_t comma = qualifiers.find(',');
                const std::string_view qualifier = trimmed(qualifiers.substr(0, comma));
                if (keepsQualifier(qualifier, varying)) {
                    if (!kept.empty()) kept += ", ";

                    kept += qualifier;
                }

                if (comma == std::string_view::npos) break;

                qualifiers.remove_prefix(comma + 1);
            }

            return kept;
        }

        std::string glDeclaration(std::string_view line, Stage stage) {
            const std::string_view decl = trimmed(line);
            const size_t close = decl.find(')');
            if (!decl.starts_with(kLayout) || close == std::string_view::npos) return std::string(line);

            const std::string_view rest = trimmed(decl.substr(close + 1));
            const std::string_view qualifiers = decl.substr(kLayout.size(), close - kLayout.size());
            const std::string kept = glQualifiers(qualifiers, isVarying(storageWord(rest), stage));
            if (kept.empty()) return std::string(rest);

            return "layout(" + kept + ") " + std::string(rest);
        }

        std::string_view withoutLayout(std::string_view decl) {
            const std::string_view t = trimmed(decl);
            if (!t.starts_with(kLayout)) return t;

            return trimmed(t.substr(t.find(')') + 1));
        }

        std::string withGlBuiltins(std::string line) {
            constexpr std::string_view kVulkan = "gl_VertexIndex";
            constexpr std::string_view kGl = "gl_VertexID";
            size_t at = 0;
            while ((at = line.find(kVulkan, at)) != std::string::npos) {
                const size_t end = at + kVulkan.size();
                if (end < line.size() && isIdentifierChar(line[end])) {
                    at = end;
                    continue;
                }

                line.replace(at, kVulkan.size(), kGl);
                at += kGl.size();
            }

            return line;
        }

        bool opensUniformBlock(std::string_view decl) {
            const std::string_view t = withoutLayout(decl);

            return t.starts_with("uniform ") && t.ends_with("{");
        }

        class GlAdapter {
        public:
            GlAdapter(Stage stage, std::string_view versionPrefix) : stage_(stage), out_(versionPrefix) {}

            void line(std::string_view line) {
                const std::string_view t = trimmed(line);
                if (t.starts_with("#version")) return;

                if (inBlock_) {
                    blockLine(t);

                    return;
                }

                const std::string decl = glDeclaration(line, stage_);
                if (opensUniformBlock(decl)) {
                    inBlock_ = true;

                    return;
                }

                append(withGlBuiltins(withoutInstanceNames(decl)));
            }

            std::string finish() { return std::move(out_); }

        private:
            void blockLine(std::string_view t) {
                if (!t.starts_with("}")) {
                    if (!t.empty()) append("uniform " + std::string(t));

                    return;
                }

                inBlock_ = false;
                const std::string_view instance = trimmed(t.substr(1, t.find(';') - 1));
                if (!instance.empty()) instancePrefixes_.push_back(std::string(instance) + ".");
            }

            std::string withoutInstanceNames(std::string line) const {
                for (const std::string &prefix: instancePrefixes_) {
                    size_t at = 0;
                    while ((at = line.find(prefix, at)) != std::string::npos) {
                        if (at > 0 && isIdentifierChar(line[at - 1])) {
                            at += prefix.size();
                            continue;
                        }

                        line.erase(at, prefix.size());
                    }
                }

                return line;
            }

            void append(std::string_view line) {
                out_ += line;
                out_ += '\n';
            }

            Stage stage_;
            std::string out_;
            bool inBlock_ = false;
            std::vector<std::string> instancePrefixes_;
        };
    }

    std::string adaptForGl(std::string_view vulkanSource, Stage stage, std::string_view versionPrefix) {
        GlAdapter adapter(stage, versionPrefix);
        while (!vulkanSource.empty()) {
            const size_t end = vulkanSource.find('\n');
            adapter.line(vulkanSource.substr(0, end));
            if (end == std::string_view::npos) break;

            vulkanSource.remove_prefix(end + 1);
        }

        return adapter.finish();
    }
}
