#include "protocol/command_ring.h"

#include "protocol/interned_table.inc"

#include <optional>

namespace creact::ring {
    static_assert(kDataBase % 8 == 0, "f64 payloads are aligned relative to the ring base");
    static_assert(kDynamicKeyBase + kMaxDynamicKeys <= 0x10000u, "SET_PROPS entries carry u16 key ids");
    static_assert(kDynamicKeyBase == CREACT_RING_DYNAMIC_KEY_BASE);
    static_assert(kDynamicValueBase == CREACT_RING_DYNAMIC_VALUE_BASE);
    static_assert(kMaxDynamicKeys == CREACT_RING_MAX_DYNAMIC_KEYS);
    static_assert(kMaxDynamicValues == CREACT_RING_MAX_DYNAMIC_VALUES);

    namespace {
        const std::string kEmptyString;

        bool isDynamicKeyId(uint32_t id) {
            return id >= kDynamicKeyBase && id - kDynamicKeyBase < kMaxDynamicKeys;
        }

        bool isDynamicValueId(uint32_t id) {
            return id >= kDynamicValueBase && id - kDynamicValueBase < kMaxDynamicValues;
        }
    }

    uint32_t vocabVersion() {
        return uint32_t(CREACT_RING_VOCAB_VERSION);
    }

    Decoder::Decoder() {
        keys_.resize(size_t(kStaticPropKeyCount) + 1);
        for (unsigned i = 0; i < kStaticPropKeyCount; ++i) {
            keys_[i + 1] = kStaticPropKeys[i];
        }

        values_.resize(size_t(kStaticKeywordValueCount) + 1);
        for (unsigned i = 0; i < kStaticKeywordValueCount; ++i) {
            auto &e = values_[i + 1];
            e.text = kStaticKeywordValues[i];
            e.value = resolveValue(e.text);
            e.valid = true;
        }
    }

    PropValue Decoder::resolveValue(const std::string &s) const {
        if (const std::optional<Color> c = Color::parseCSS(s)) return PropValue{*c};

        return PropValue{s};
    }

    const std::string &Decoder::keyName(uint32_t id) const {
        if (id == 0 || id >= keys_.size()) return kEmptyString;

        return keys_[id];
    }

    const std::string &Decoder::valueText(uint32_t id) const {
        const Interned *e = internedValue(id);

        return e ? e->text : kEmptyString;
    }

    const Decoder::Interned *Decoder::internedValue(uint32_t id) const {
        if (id == 0 || id >= values_.size() || !values_[id].valid) return nullptr;

        return &values_[id];
    }

    bool Decoder::defineKey(DefineKind kind, uint32_t id, std::string_view utf8) {
        if (kind == DefineKind::PropKey && isDynamicKeyId(id)) {
            if (id >= keys_.size()) keys_.resize(size_t(id) + 1);

            keys_[id].assign(utf8);

            return true;
        }

        if (kind == DefineKind::Value && isDynamicValueId(id)) {
            if (id >= values_.size()) values_.resize(size_t(id) + 1);

            auto &e = values_[id];
            e.text.assign(utf8);
            e.value = resolveValue(e.text);
            e.valid = true;

            return true;
        }

        return false;
    }

    void Decoder::resetDynamicTables() {
        keys_.resize(size_t(kStaticPropKeyCount) + 1);
        values_.resize(size_t(kStaticKeywordValueCount) + 1);
    }
}
