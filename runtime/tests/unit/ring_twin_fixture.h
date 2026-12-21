#ifndef CREACT_TESTS_UNIT_RING_TWIN_FIXTURE_H
#define CREACT_TESTS_UNIT_RING_TWIN_FIXTURE_H

#include "mini_driver.h"
#include "ring_encoder.h"
#include "tree_diff.h"

#include "protocol/command_ring.h"

#include <cstdint>
#include <string>

namespace creact::test {
    struct RingTwins {
        MiniDriver binary;
        MiniDriver json;
        creact::ring::Decoder decoder;

        explicit RingTwins(const char *type = "box", creact::StyleTable *styles = nullptr) {
            if (styles) {
                binary.setStyleTable(styles);
                json.setStyleTable(styles);
            }

            binary.createAt(1, type);
            json.createAt(1, type);
            decoder.setDriver(&binary);
        }

        RingTwins(const RingTwins &) = delete;

        RingTwins &operator=(const RingTwins &) = delete;

        uint16_t key(const char *name) const { return keyId(decoder, name); }

        bool decode(const RingEncoder &e, creact::ring::DecodeStats *stats = nullptr) {
            return decoder.decode(e.buf, stats);
        }

        void setJson(const std::string &props) { json.setProps(1, props.c_str(), props.size()); }

        void settle() {
            binary.setRoot(1);
            json.setRoot(1);
            binary.calculate(400.0f, 400.0f);
            json.calculate(400.0f, 400.0f);
        }

        creact::PrimitiveNode *decoded() const { return binary.node(1); }

        creact::PrimitiveNode *parsed() const { return json.node(1); }

        Diff diff() const { return diffTrees(binary.root(), json.root()); }
    };
}

#endif
