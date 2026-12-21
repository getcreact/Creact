#ifndef CREACT_HOST_HANDLE_TABLE_H
#define CREACT_HOST_HANDLE_TABLE_H

#include "render/node_handle.h"

#include <cstdint>
#include <vector>

namespace creact {
    class HandleTable {
    public:
        static constexpr uint32_t kNull = 0;
        static constexpr uint32_t kIndexBits = kNodeHandleIndexBits;
        static constexpr uint32_t kIndexMask = kNodeHandleIndexMask;
        static constexpr uint32_t kGenShift = kIndexBits;

        HandleTable();

        uint32_t allocate(void *ptr);

        void release(uint32_t handle);

        void *lookup(uint32_t handle) const;

        template<typename T>
        T *lookupAs(uint32_t handle) const {
            return static_cast<T *>(lookup(handle));
        }

        size_t liveCount() const { return liveCount_; }

    private:
        struct Slot {
            void *ptr = nullptr;
            uint8_t gen = 1;
            bool live = false;
        };

        std::vector<Slot> slots_;
        std::vector<uint32_t> freeIndices_;
        size_t liveCount_ = 0;

        static uint32_t pack(uint32_t index, uint8_t gen) {
            return (uint32_t(gen) << kGenShift) | (index & kIndexMask);
        }

        static uint32_t indexOf(uint32_t handle) { return nodeHandleIndex(handle); }

        static uint8_t genOf(uint32_t handle) { return uint8_t(handle >> kGenShift); }
    };
}

#endif
