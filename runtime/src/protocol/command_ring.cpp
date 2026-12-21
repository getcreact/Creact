#include "protocol/command_ring.h"

#include "diagnostics/log.h"
#include "protocol/ring_reader.h"

#include <exception>
#include <optional>

namespace creact::ring {
    namespace {
        size_t treeOpArity(Op op) {
            switch (op) {
                case Op::AppendChild:
                case Op::RemoveChild: return 2;
                case Op::InsertBefore: return 3;
                default: return 1;
            }
        }

        std::optional<DefineKind> defineKindOf(uint32_t arg) {
            if (arg == static_cast<uint32_t>(DefineKind::PropKey)) return DefineKind::PropKey;

            if (arg == static_cast<uint32_t>(DefineKind::Value)) return DefineKind::Value;

            return std::nullopt;
        }
    }

    bool Decoder::decode(std::span<const uint8_t> frame, DecodeStats *stats) {
        if (stats) *stats = DecodeStats{};

        if (frame.empty() || !driver_) return true;

        const size_t len = frame.size();
        bytesDrained_ += len;
        Reader r(frame.data(), len);
        FrameFailure failure;
        if (!decodeCommands(r, stats, &failure)) {
            rejectFrame(failure.why, failure.at, len, stats);

            return false;
        }

        noteDeliveredFrame();

        return true;
    }

    bool Decoder::decodeCommands(Reader &r, DecodeStats *stats, FrameFailure *failure) {
        try {
            while (!r.atEnd()) {
                failure->at = r.offset();
                if (!decodeCommand(r, stats)) {
                    failure->why = r.error() ? r.error() : "decode failed";

                    return false;
                }
            }
        } catch (const std::exception &e) {
            failure->why = std::string("exception while applying a command: ") + e.what();

            return false;
        } catch (...) {
            failure->why = "unknown exception while applying a command";

            return false;
        }

        return true;
    }

    void Decoder::rejectFrame(const std::string &why, size_t failedAt, size_t len, DecodeStats *stats) {
        resetDynamicTables();
        if (stats) {
            stats->error = why;
            stats->failedAt = failedAt;
        }

        if (failedFramesInIncident_++ == 0) {
            CREACT_LOG_ERROR("command ring: %s (command at byte %zu of %zu). It and the rest of the frame were not "
                             "applied, the dynamic tables were reset and the runtime re-sends the rest as JSON",
                             why.c_str(), failedAt, len);
        }
    }

    void Decoder::noteDeliveredFrame() {
        if (failedFramesInIncident_ == 0) return;

        CREACT_LOG_INFO("command ring: recovered after %u failed flush(es)", failedFramesInIncident_);
        failedFramesInIncident_ = 0;
    }

    bool Decoder::decodeCommand(Reader &r, DecodeStats *stats) {
        if (!r.aligned4()) return r.fail("command not 4-byte aligned");

        uint32_t word = 0;
        if (!r.u32(&word)) return false;

        if (stats) stats->commands++;

        const auto op = static_cast<Op>(word & 0xFFu);
        const uint32_t arg = word >> 8;
        switch (op) {
            case Op::Nop: return true;
            case Op::Create: return decodeCreate(r);
            case Op::Destroy:
            case Op::AppendChild:
            case Op::RemoveChild:
            case Op::InsertBefore:
            case Op::SetRoot: return decodeTreeOp(r, op);
            case Op::DefineKey: return decodeDefine(r, arg, stats);
            case Op::SetProps: return decodeSetProps(r, arg, stats);
            case Op::ResetTables: resetDynamicTables(); return true;
            default: return r.fail("unknown opcode");
        }
    }

    bool Decoder::decodeCreate(Reader &r) {
        uint32_t handle = 0;
        if (!r.u32(&handle)) return false;

        if (handle == 0) return r.fail("CREATE announces handle 0");

        return true;
    }

    bool Decoder::decodeTreeOp(Reader &r, Op op) {
        uint32_t a[3] = {};
        if (!r.u32s(a, treeOpArity(op))) return false;

        switch (op) {
            case Op::Destroy: driver_->destroyPrimitive(a[0]); break;
            case Op::AppendChild: driver_->appendChild(a[0], a[1]); break;
            case Op::RemoveChild: driver_->removeChild(a[0], a[1]); break;
            case Op::InsertBefore: driver_->insertBefore(a[0], a[1], a[2]); break;
            default: driver_->setRoot(a[0]); break;
        }

        return true;
    }

    bool Decoder::decodeDefine(Reader &r, uint32_t arg, DecodeStats *stats) {
        uint32_t id = 0;
        uint32_t byteLen = 0;
        std::string_view text;
        if (!r.u32(&id) || !r.u32(&byteLen) || !r.paddedBytes(byteLen, &text)) return false;

        const std::optional<DefineKind> kind = defineKindOf(arg);
        if (!kind) return r.fail("unknown DEFINE_KEY kind");

        if (!defineKey(*kind, id, text)) return r.fail("DEFINE_KEY id outside the dynamic range");

        if (stats) stats->defineKeys++;

        return true;
    }
}
