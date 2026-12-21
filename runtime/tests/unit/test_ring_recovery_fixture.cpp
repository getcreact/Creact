#include <doctest/doctest.h>

#include "engine_test_support.h"
#include "file_fixtures.h"
#include "mini_driver.h"
#include "op_log.h"
#include "tree_diff.h"

#include "protocol/command_ring.h"

#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <vector>

namespace creact::test {
    namespace {
        constexpr uint32_t kDeliveredFrame = 'F';
        constexpr uint32_t kRejectedFrame = 'X';
        constexpr uint32_t kJsonOp = 'J';

        struct TranscriptRecord {
            uint32_t kind = 0;
            uint32_t arg = 0;
            const uint8_t *data = nullptr;
            size_t len = 0;
        };

        uint32_t readU32(const std::string &blob, size_t at) {
            uint32_t v = 0;
            std::memcpy(&v, blob.data() + at, 4);

            return v;
        }

        std::vector<TranscriptRecord> parseTranscript(const std::string &blob) {
            std::vector<TranscriptRecord> records;
            size_t off = 0;
            while (off + 12 <= blob.size()) {
                TranscriptRecord r{readU32(blob, off), readU32(blob, off + 4), nullptr, readU32(blob, off + 8)};
                off += 12;
                REQUIRE(off + r.len <= blob.size());
                r.data = reinterpret_cast<const uint8_t *>(blob.data()) + off;
                off += (r.len + 3) & ~size_t(3);
                records.push_back(r);
            }
            REQUIRE(off == blob.size());

            return records;
        }

        void applyJsonOp(MiniDriver &driver, const TranscriptRecord &r) {
            LogOp op;
            const std::string line(reinterpret_cast<const char *>(r.data), r.len);
            REQUIRE_MESSAGE(parseOp(splitTabs(line), &op), line);
            replayOps(driver, {op});
        }

        int replayTranscript(MiniDriver &driver, ring::Decoder &dec, const std::vector<TranscriptRecord> &records) {
            int rejected = 0;
            for (const TranscriptRecord &r: records) {
                ring::DecodeStats st;
                if (r.kind == kDeliveredFrame) {
                    REQUIRE_MESSAGE(dec.decode(std::span(r.data, r.len), &st), st.error);
                } else if (r.kind == kRejectedFrame) {
                    REQUIRE_MESSAGE(dec.decode(std::span(r.data, r.arg), &st), st.error);
                    dec.rejectFrame("injected rejection", r.arg, r.len, nullptr);
                    ++rejected;
                } else {
                    REQUIRE(r.kind == kJsonOp);
                    applyJsonOp(driver, r);
                }
            }

            return rejected;
        }
    }

    TEST_CASE("ring recovery: after rejected flushes the ring and its JSON replays rebuild the JSON tree") {
        LogCapture log;
        const std::vector<LogOp> ops = parseOpLog(readFile(ringFixture("ring_recovery.log")));
        const std::string blob = readFile(ringFixture("ring_recovery.bin"));
        REQUIRE_FALSE(ops.empty());

        MiniDriver json;
        replayOps(json, ops);

        MiniDriver bin;
        createLoggedNodes(bin, ops);
        ring::Decoder dec;
        dec.setDriver(&bin);
        CHECK(replayTranscript(bin, dec, parseTranscript(blob)) == 2);
        CHECK(log.contains("injected rejection"));

        json.calculate(1280.0f, 720.0f);
        bin.calculate(1280.0f, 720.0f);
        const Diff d = diffTrees(json.root(), bin.root());
        CHECK_MESSAGE(d.same, "at " << d.path << ": " << d.what);
    }
}
