#include "input/router/event_json_path.h"

#include "core/json_write.h"
#include "input/node_coordinates.h"
#include "render/primitive_node.h"

#include <charconv>
#include <cmath>
#include <utility>
#include <vector>

namespace creact {
    namespace {
        constexpr int kTimeDecimals = 3;

        class Tail {
        public:
            explicit Tail(const JsonObject &head) : out_(head.str()) { out_.pop_back(); }

            void time(double timeMs) {
                if (timeMs <= 0.0) return;

                field("t");
                appendFixed(timeMs, kTimeDecimals);
            }

            void path(const NodePath &path) {
                field("path");
                out_ += '[';
                for (size_t i = 0; i < path.size(); ++i) {
                    if (i) out_ += ',';

                    char buf[16];
                    const auto r = std::to_chars(buf, buf + sizeof(buf), path[i]->handle);
                    out_.append(buf, r.ptr);
                }
                out_ += ']';
            }

            void localBoxes(const NodePath &path, float x, float y) {
                field("local");
                out_ += '[';
                const std::vector<Point2D> locals = localPointsAlong(path, Point2D{x, y});
                for (size_t i = 0; i < path.size(); ++i) {
                    for (const float v: {locals[i].x, locals[i].y, path[i]->layout.w, path[i]->layout.h}) {
                        if (out_.back() != '[') out_ += ',';

                        appendFixed(v, kPointerDecimals);
                    }
                }
                out_ += ']';
            }

            std::string str() && { return std::move(out_) + '}'; }

        private:
            void field(const char *key) {
                if (out_.size() > 1) out_ += ',';

                out_ += '"';
                out_ += key;
                out_ += "\":";
            }

            void appendFixed(double value, int decimals) {
                char buf[64];
                const double v = std::isfinite(value) ? value : 0.0;
                const auto r = std::to_chars(buf, buf + sizeof(buf), v, std::chars_format::fixed, decimals);
                out_.append(buf, r.ptr);
            }

            std::string out_;
        };
    }

    std::string withPath(const JsonObject &json, const NodePath &path, double timeMs) {
        Tail tail(json);
        tail.time(timeMs);
        tail.path(path);

        return std::move(tail).str();
    }

    std::string withPointerPath(const JsonObject &json, const PointerFields &f, const NodePath &path) {
        Tail tail(json);
        tail.time(f.timeMs);
        tail.path(path);
        tail.localBoxes(path, f.x, f.y);

        return std::move(tail).str();
    }
}
