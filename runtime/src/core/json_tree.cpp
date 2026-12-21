#include "core/json_tree.h"

#include "core/json_scan.h"

#include <algorithm>
#include <string>
#include <utility>

namespace creact {
    namespace {
        constexpr int kMaxDepth = 32;

        bool parseNode(JsonScanner &s, JsonNode &out, int depth);

        template<class ParseItem>
        bool parseList(JsonScanner &s, char open, char close, ParseItem &&parseItem) {
            if (!s.expect(open)) return false;

            if (s.peek(close)) return s.expect(close);

            for (;;) {
                if (!parseItem()) return false;

                if (!s.peek(',')) return s.expect(close);

                s.expect(',');
            }
        }

        bool parseArray(JsonScanner &s, JsonNode &out, int depth) {
            out.kind = JsonNode::Kind::Array;

            return parseList(s, '[', ']', [&] { return parseNode(s, out.items.emplace_back(), depth + 1); });
        }

        bool parseObject(JsonScanner &s, JsonNode &out, int depth) {
            out.kind = JsonNode::Kind::Object;

            return parseList(s, '{', '}', [&] {
                std::string key;
                if (!s.parseString(&key) || !s.expect(':')) return false;

                return parseNode(s, out.fields.emplace_back(JsonField{std::move(key), {}}).value, depth + 1);
            });
        }

        bool parseScalar(JsonScanner &s, JsonNode &out) {
            if (*s.p == '"') {
                out.kind = JsonNode::Kind::String;

                return s.parseString(&out.text);
            }

            if (s.matchLiteral("true") || s.matchLiteral("false") || s.matchLiteral("null")) return true;

            out.kind = JsonNode::Kind::Number;

            return s.parseNumber(&out.number);
        }

        bool parseNode(JsonScanner &s, JsonNode &out, int depth) {
            if (depth > kMaxDepth) return s.fail("nested too deep");

            s.skipWS();
            if (s.eof()) return s.fail("unexpected eof");

            if (*s.p == '[') return parseArray(s, out, depth);

            if (*s.p == '{') return parseObject(s, out, depth);

            return parseScalar(s, out);
        }

        bool parseDocument(JsonScanner &s, JsonNode &root) {
            if (!parseNode(s, root, 0)) return false;

            s.skipWS();

            return s.eof() || s.fail("unexpected data after the document at byte " + std::to_string(s.offset()));
        }
    }

    const JsonNode *JsonNode::field(std::string_view name) const {
        const auto it = std::ranges::find_if(fields, [name](const auto &f) { return f.name == name; });

        return it == fields.end() ? nullptr : &it->value;
    }

    std::optional<JsonNode> parseJsonTree(std::string_view json, std::string *error) {
        JsonScanner scanner(json.data(), json.size());
        JsonNode root;
        if (parseDocument(scanner, root)) return root;

        if (error) *error = scanner.err;

        return std::nullopt;
    }
}
