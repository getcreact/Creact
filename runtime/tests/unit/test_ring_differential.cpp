#include <doctest/doctest.h>

#include "file_fixtures.h"
#include "mini_driver.h"
#include "op_log.h"
#include "tree_diff.h"

#include "protocol/command_ring.h"

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace creact::test {
    namespace {
        struct Frame {
            const uint8_t *data;
            size_t len;
        };

        std::optional<std::vector<Frame>> parseFrames(const std::string &blob) {
            std::vector<Frame> frames;
            const auto *bytes = reinterpret_cast<const uint8_t *>(blob.data());
            size_t off = 0;
            while (off + 4 <= blob.size()) {
                uint32_t n = 0;
                std::memcpy(&n, bytes + off, 4);
                off += 4;
                if (off + n > blob.size()) return std::nullopt;

                frames.push_back(Frame{bytes + off, n});
                off += n;
            }
            if (off != blob.size()) return std::nullopt;

            return frames;
        }

        void requireFixture(const char *name) {
            REQUIRE_MESSAGE(std::filesystem::exists(ringFixture(name)), "missing runtime/tests/unit/fixtures/"
                                                                            << name << ", regenerate it with "
                                                                            << "`bun run generate ring-fixtures`");
        }

        ring::DecodeStats decodeFrames(MiniDriver &driver, const std::vector<Frame> &frames, ring::Decoder &dec) {
            dec.setDriver(&driver);
            ring::DecodeStats total;
            for (const Frame &f: frames) {
                ring::DecodeStats st;
                REQUIRE_MESSAGE(dec.decode(std::span(f.data, f.len), &st), st.error);
                total.commands += st.commands;
                total.setProps += st.setProps;
                total.entries += st.entries;
                total.defineKeys += st.defineKeys;
            }

            return total;
        }

        struct ReplayedTrees {
            std::vector<LogOp> ops;
            std::string binBlob;
            std::vector<Frame> frames;
            MiniDriver json;
            MiniDriver bin;
            ring::Decoder dec;
            ring::DecodeStats total;

            ReplayedTrees() {
                requireFixture("ring_cases.log");
                requireFixture("ring_cases.bin");
                ops = parseOpLog(readFile(ringFixture("ring_cases.log")));
                binBlob = readFile(ringFixture("ring_cases.bin"));
                const std::optional<std::vector<Frame>> parsed = parseFrames(binBlob);
                REQUIRE(parsed.has_value());
                frames = *parsed;

                replayOps(json, ops);
                createLoggedNodes(bin, ops);
                total = decodeFrames(bin, frames, dec);
            }

            Diff diffAt(float w, float h) {
                json.calculate(w, h);
                bin.calculate(w, h);

                return diffTrees(json.root(), bin.root());
            }
        };
    }

    TEST_CASE("ring differential: binary and JSON encodings produce identical trees") {
        ReplayedTrees trees;
        REQUIRE(trees.ops.size() > 100);
        REQUIRE_FALSE(trees.frames.empty());
        INFO("ring: " << trees.total.commands << " commands, " << trees.total.setProps << " SET_PROPS, "
                      << trees.total.entries << " entries, " << trees.total.defineKeys << " DEFINE_KEY, "
                      << trees.dec.bytesDrained() << " bytes over " << trees.frames.size() << " flushes");

        const Diff d = trees.diffAt(1280.0f, 720.0f);
        CHECK_MESSAGE(d.same, "at " << d.path << ": " << d.what);
    }

    TEST_CASE("ring differential: the trees stay identical at several viewport sizes") {
        ReplayedTrees trees;

        for (const auto &viewport:
             {std::pair<float, float>{320.0f, 640.0f}, std::pair<float, float>{1920.0f, 1080.0f},
              std::pair<float, float>{800.0f, 600.0f}}) {
            const float w = viewport.first;
            const float h = viewport.second;
            const Diff d = trees.diffAt(w, h);
            CHECK_MESSAGE(d.same, "at " << w << "x" << h << " " << d.path << ": " << d.what);
        }
    }
}
