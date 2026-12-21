#include "host/handle_table.h"

namespace creact {
    HandleTable::HandleTable() {
        slots_.push_back(Slot{});
    }

    uint32_t HandleTable::allocate(void *ptr) {
        uint32_t index;
        if (!freeIndices_.empty()) {
            index = freeIndices_.back();
            freeIndices_.pop_back();
        } else {
            index = static_cast<uint32_t>(slots_.size());
            if (index > kIndexMask) return kNull;

            slots_.emplace_back();
        }

        Slot &s = slots_[index];
        s.ptr = ptr;
        s.live = true;
        ++liveCount_;

        return pack(index, s.gen);
    }

    void HandleTable::release(uint32_t handle) {
        if (handle == kNull) return;

        const uint32_t i = indexOf(handle);
        if (i >= slots_.size()) return;

        Slot &s = slots_[i];
        if (!s.live || s.gen != genOf(handle)) return;

        s.live = false;
        s.ptr = nullptr;
        ++s.gen;
        if (s.gen == 0) s.gen = 1;

        freeIndices_.push_back(i);
        --liveCount_;
    }

    void *HandleTable::lookup(uint32_t handle) const {
        if (handle == kNull) return nullptr;

        const uint32_t i = indexOf(handle);
        if (i >= slots_.size()) return nullptr;

        const Slot &s = slots_[i];
        if (!s.live || s.gen != genOf(handle)) return nullptr;

        return s.ptr;
    }
}
