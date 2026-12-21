#ifndef CREACT_PROTOCOL_WIRE_LAYOUT_H
#define CREACT_PROTOCOL_WIRE_LAYOUT_H

#include <cstdint>

namespace creact {
    namespace ring {
        inline constexpr uint32_t kMagic = 0x52435243u;
        inline constexpr uint32_t kWireVersion = 2u;
        inline constexpr uint32_t kHeaderBytes = 16u;
        inline constexpr uint32_t kDefaultCapacity = 1048576u;
        inline constexpr uint32_t kDynamicKeyBase = 16384u;
        inline constexpr uint32_t kMaxDynamicKeys = 16384u;
        inline constexpr uint32_t kDynamicValueBase = 16384u;
        inline constexpr uint32_t kMaxDynamicValues = 16384u;

        enum class Op : uint8_t {
            Nop = 0,
            Create = 1,
            Destroy = 2,
            AppendChild = 3,
            RemoveChild = 4,
            InsertBefore = 5,
            SetRoot = 6,
            DefineKey = 7,
            SetProps = 8,
            ResetTables = 9,
        };

        enum class Tag : uint8_t {
            Null = 0,
            Bool = 1,
            I32 = 2,
            F32 = 3,
            F64 = 4,
            StrId = 5,
            Utf8 = 6,
            StrArr = 7,
            NumArr = 8,
        };

        enum class DefineKind : uint8_t {
            PropKey = 0,
            Value = 1,
        };

        enum class TypeId : uint8_t {
            Box = 0,
            Text = 1,
            Image = 2,
            NineSlice = 3,
            Sprite = 4,
            TextInput = 5,
            Svg = 6,
        };

        namespace surface {
            inline constexpr const char *kRing = "ring";
            inline constexpr const char *kDataBase = "ringDataBase";
            inline constexpr const char *kCapacity = "ringCapacity";
            inline constexpr const char *kWireVersion = "ringWireVersion";
            inline constexpr const char *kVocabVersion = "ringVocabVersion";
            inline constexpr const char *kFlush = "flush";
            inline constexpr const char *kPutUtf8 = "putUtf8";
            inline constexpr const char *kStats = "ringStats";
        }
    }
}

#endif
