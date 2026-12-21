#include "layout/props/props_json.h"

#include "core/json_scan.h"
#include "core/number_text.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    namespace {
        bool isClassKey(std::string_view key) {
            return key == "className" || key == "class";
        }

        bool isNumberArrayKey(std::string_view key) {
            return key == "uv" || key == "slices" || key == "assetSize";
        }

        struct PropsParser : JsonScanner {
            using JsonScanner::JsonScanner;

            template<class Element>
            bool parseArray(std::vector<Element> *out, bool (PropsParser::*parseElement)(Element *)) {
                ++p;
                while (!peek(']')) {
                    Element e{};
                    if (!(this->*parseElement)(&e)) return false;

                    out->push_back(std::move(e));
                    if (peek(',')) {
                        ++p;
                        continue;
                    }

                    if (!peek(']')) return fail("expected ',' or ']' in array");
                }
                ++p;

                return true;
            }

            bool parseClassNames(DecodedProps *out) {
                out->hasClassNames = true;
                skipWS();
                if (!eof() && *p == '[') return parseArray<std::string>(&out->classNames, &PropsParser::parseString);

                PropValue v;
                bool wasNull = false;
                if (!parseScalar<PropValue, Color>(&v, &wasNull, false)) return false;

                if (auto *s = std::get_if<std::string>(&v)) out->classNames.push_back(std::move(*s));

                return true;
            }

            bool parseValue(const std::string &key, DecodedProps *out) {
                skipWS();
                if (eof()) return fail("unexpected eof");

                if (*p == '{') return fail("nested objects not supported");

                if (*p == '[') {
                    if (!isNumberArrayKey(key)) return fail("unexpected array");

                    std::vector<double> numbers;
                    if (!parseArray<double>(&numbers, &PropsParser::parseNumber)) return false;

                    if (!numbers.empty()) out->props.set(key, joinNumbers(numbers));

                    return true;
                }

                PropValue v;
                bool wasNull = false;
                if (!parseScalar<PropValue, Color>(&v, &wasNull, isColorKey(key))) return false;

                if (!std::holds_alternative<std::monostate>(v) || wasNull) out->props.set(key, std::move(v));

                return true;
            }

            bool parseMember(DecodedProps *out) {
                std::string key;
                if (!parseString(&key) || !expect(':')) return false;

                if (isClassKey(key)) return parseClassNames(out);

                return parseValue(key, out);
            }

            bool parseObject(DecodedProps *out) {
                if (!expect('{')) return false;

                while (!peek('}')) {
                    if (!parseMember(out)) return false;

                    if (peek(',')) {
                        ++p;
                        continue;
                    }

                    if (!peek('}')) return fail("expected ',' or '}'");
                }
                ++p;

                return true;
            }
        };
    }

    std::optional<DecodedProps> decodePropsJson(std::string_view json, std::string *error) {
        PropsParser parser(json.data(), json.size());
        DecodedProps decoded;
        if (parser.parseObject(&decoded)) return decoded;

        if (error) *error = parser.err;

        return std::nullopt;
    }
}
