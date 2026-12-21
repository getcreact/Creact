#include "render/style/animation/keyframes.h"

#include "core/json_scan.h"
#include "render/style/animation/easing_parser.h"
#include "render/style/css_number.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace creact {
    namespace {
        using PropList = std::vector<std::pair<std::string, PropValue>>;

        struct KeyframeParser : JsonScanner {
            using JsonScanner::JsonScanner;

            template<class OnMember>
            bool parseMembers(OnMember onMember) {
                if (!expect('{')) return false;

                while (!peek('}')) {
                    std::string key;
                    if (!parseString(&key) || !expect(':') || !onMember(key)) return false;

                    if (peek(',')) {
                        ++p;
                        continue;
                    }

                    if (!peek('}')) return fail("expected ',' or '}'");
                }
                ++p;

                return true;
            }

            template<class OnElement>
            bool parseElements(OnElement onElement) {
                if (!expect('[')) return false;

                while (!peek(']')) {
                    if (!onElement()) return false;

                    if (peek(',')) {
                        ++p;
                        continue;
                    }

                    if (!peek(']')) return fail("expected ',' or ']'");
                }
                ++p;

                return true;
            }

            bool skipValue() {
                PropValue ignored;

                return parseScalar<PropValue, Color>(&ignored, nullptr, true);
            }

            bool parseProps(PropList *out) {
                return parseMembers([&](const std::string &key) {
                    PropValue v;
                    if (!parseScalar<PropValue, Color>(&v, nullptr, isColorKey(key))) return false;

                    if (!std::holds_alternative<std::monostate>(v)) out->emplace_back(key, std::move(v));

                    return true;
                });
            }

            bool parseStopMember(const std::string &key, KeyframeStop *stop) {
                if (key == "props") return parseProps(&stop->props);

                if (key != "offset") return skipValue();

                double n = 0;
                if (!parseNumber(&n)) return false;

                stop->offset = clampToFloat(n);

                return true;
            }

            bool parseStop(std::vector<KeyframeStop> *out) {
                KeyframeStop stop;
                if (!parseMembers([&](const std::string &key) { return parseStopMember(key, &stop); })) return false;

                out->push_back(std::move(stop));

                return true;
            }

            bool parseStops(std::vector<KeyframeStop> *out) {
                return parseElements([&] { return parseStop(out); });
            }

            bool parseKeyframesBody(Keyframes *kf) {
                if (peek('[')) return parseStops(&kf->stops);

                if (!peek('{')) return fail("expected '[' or '{' for keyframes value");

                return parseMembers(
                    [&](const std::string &key) { return key == "stops" ? parseStops(&kf->stops) : skipValue(); });
            }

            bool parseRoot(KeyframeMap *out) {
                return parseMembers([&](const std::string &name) {
                    Keyframes kf;
                    kf.name = name;
                    if (!parseKeyframesBody(&kf)) return false;

                    (*out)[name] = std::move(kf);

                    return true;
                });
            }
        };

        void extractStopEasing(KeyframeStop &stop) {
            PropList &props = stop.props;
            const auto it = std::ranges::find_if(props,
                                                 [](const auto &p) { return p.first == "animationTimingFunction"; });
            if (it == props.end()) return;

            if (const auto *s = std::get_if<std::string>(&it->second)) stop.easing = parseEasing(*s);

            props.erase(it);
        }

        void extractStopEasings(KeyframeMap &entries) {
            for (auto &[name, keyframes]: entries) {
                for (KeyframeStop &stop: keyframes.stops) extractStopEasing(stop);
            }
        }
    }

    bool KeyframeTable::loadFromJSON(std::string_view json, std::string *error) {
        entries_.clear();
        if (json.empty()) return true;

        KeyframeParser parser(json.data(), json.size());
        KeyframeMap parsed;
        if (!parser.parseRoot(&parsed)) {
            if (error) *error = parser.err;

            return false;
        }

        extractStopEasings(parsed);
        entries_ = std::move(parsed);

        return true;
    }

    const Keyframes *KeyframeTable::lookup(std::string_view name) const {
        const auto it = entries_.find(name);

        return it == entries_.end() ? nullptr : &it->second;
    }
}
