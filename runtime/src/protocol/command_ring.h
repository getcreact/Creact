#ifndef CREACT_PROTOCOL_COMMAND_RING_H
#define CREACT_PROTOCOL_COMMAND_RING_H

#include "engine/primitive_driver.h"
#include "protocol/wire_layout.h"
#include "render/primitive_node.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    namespace ring {
        inline constexpr uint32_t kDataBase = kHeaderBytes;

        uint32_t vocabVersion();

        struct DecodeStats {
            uint32_t commands = 0;
            uint32_t setProps = 0;
            uint32_t entries = 0;
            uint32_t defineKeys = 0;
            size_t failedAt = 0;
            std::string error;
        };

        class Reader;

        class Decoder {
        public:
            Decoder();

            void setDriver(IPrimitiveDriver *d) { driver_ = d; }

            bool decode(std::span<const uint8_t> frame, DecodeStats *stats = nullptr);

            const std::string &keyName(uint32_t id) const;

            const std::string &valueText(uint32_t id) const;

            void rejectFrame(const std::string &why, size_t failedAt, size_t len, DecodeStats *stats);

            uint64_t bytesDrained() const { return bytesDrained_; }

        private:
            struct Interned {
                std::string text;
                PropValue value;
                bool valid = false;
            };

            PropValue resolveValue(const std::string &s) const;

            const Interned *internedValue(uint32_t id) const;

            struct FrameFailure {
                size_t at = 0;
                std::string why;
            };

            bool decodeCommands(Reader &r, DecodeStats *stats, FrameFailure *failure);

            bool decodeCommand(Reader &r, DecodeStats *stats);

            void resetDynamicTables();

            void noteDeliveredFrame();

            bool decodeCreate(Reader &r);

            bool decodeTreeOp(Reader &r, Op op);

            bool decodeDefine(Reader &r, uint32_t arg, DecodeStats *stats);

            bool defineKey(DefineKind kind, uint32_t id, std::string_view utf8);

            bool decodeSetProps(Reader &r, uint32_t count, DecodeStats *stats);

            bool decodeEntry(Reader &r);

            bool decodeI32Entry(Reader &r, const std::string &key);

            bool decodeF32Entry(Reader &r, const std::string &key);

            bool decodeF64Entry(Reader &r, const std::string &key);

            bool decodeStringIdEntry(Reader &r, const std::string &key);

            bool decodeUtf8Entry(Reader &r, const std::string &key, uint32_t shortLength);

            bool decodeStringArrayEntry(Reader &r, const std::string &key, uint32_t shortCount);

            bool decodeNumberArrayEntry(Reader &r, const std::string &key, uint32_t shortCount);

            void setProp(const std::string &key, PropValue value);

            IPrimitiveDriver *driver_ = nullptr;
            std::vector<std::string> keys_;
            std::vector<Interned> values_;
            uint64_t bytesDrained_ = 0;
            uint32_t failedFramesInIncident_ = 0;

            PropMap scratchProps_;
            std::vector<std::string> scratchClasses_;
            bool scratchHasClasses_ = false;
        };
    }
}

#endif
