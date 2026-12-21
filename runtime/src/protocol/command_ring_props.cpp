#include "protocol/command_ring.h"

#include "core/number_text.h"
#include "diagnostics/log.h"
#include "protocol/ring_reader.h"

#include <string>
#include <vector>

namespace creact::ring {
    namespace {
        struct EntryHeader {
            uint16_t keyId;
            Tag tag;
            uint8_t imm;
        };

        EntryHeader splitEntryHeader(uint32_t word) {
            return {uint16_t(word & 0xFFFFu), static_cast<Tag>((word >> 16) & 0xFFu), uint8_t(word >> 24)};
        }

        bool isClassKey(const std::string &k) {
            return k == "className" || k == "class";
        }

        bool isNumberArrayKey(const std::string &k) {
            return k == "uv" || k == "slices" || k == "assetSize";
        }

        void warnIgnoredList(const std::string &key) {
            diag::warnOnce("ring-list:" + key, "creact: prop '%s' does not take a list; the value is ignored",
                           key.c_str());
        }

        bool readCount(Reader &r, uint32_t shortCount, uint32_t *count) {
            *count = shortCount;

            return shortCount != 0 || r.u32(count);
        }

        std::string packNumbers(const Reader &r, uint32_t count) {
            std::vector<double> values(count);
            for (uint32_t i = 0; i < count; ++i) values[i] = r.peekF64(i);

            return joinNumbers(values);
        }
    }

    void Decoder::setProp(const std::string &key, PropValue value) {
        scratchProps_.set(key, std::move(value));
    }

    bool Decoder::decodeSetProps(Reader &r, uint32_t count, DecodeStats *stats) {
        uint32_t handle = 0;
        if (!r.u32(&handle)) return false;

        if (stats) {
            stats->setProps++;
            stats->entries += count;
        }

        scratchProps_.clear();
        scratchClasses_.clear();
        scratchHasClasses_ = false;
        for (uint32_t i = 0; i < count; ++i) {
            if (!decodeEntry(r)) return false;
        }
        driver_->setPropsDecoded(handle, scratchProps_, scratchHasClasses_ ? &scratchClasses_ : nullptr);

        return true;
    }

    bool Decoder::decodeEntry(Reader &r) {
        uint32_t word = 0;
        if (!r.u32(&word)) return false;

        const EntryHeader entry = splitEntryHeader(word);
        const std::string &key = keyName(entry.keyId);
        if (key.empty()) return r.fail("SET_PROPS references an undefined key id");

        const bool classes = isClassKey(key);
        scratchHasClasses_ = scratchHasClasses_ || classes;
        switch (entry.tag) {
            case Tag::Null:
                if (!classes) setProp(key, PropValue{});

                return true;
            case Tag::Bool: setProp(key, PropValue{entry.imm != 0}); return true;
            case Tag::I32: return decodeI32Entry(r, key);
            case Tag::F32: return decodeF32Entry(r, key);
            case Tag::F64: return decodeF64Entry(r, key);
            case Tag::StrId: return decodeStringIdEntry(r, key);
            case Tag::Utf8: return decodeUtf8Entry(r, key, entry.imm);
            case Tag::StrArr: return decodeStringArrayEntry(r, key, entry.imm);
            case Tag::NumArr: return decodeNumberArrayEntry(r, key, entry.imm);
            default: return r.fail("unknown value type tag");
        }
    }

    bool Decoder::decodeI32Entry(Reader &r, const std::string &key) {
        int32_t v = 0;
        if (!r.i32(&v)) return false;

        setProp(key, PropValue{double(v)});

        return true;
    }

    bool Decoder::decodeF32Entry(Reader &r, const std::string &key) {
        float v = 0.0f;
        if (!r.f32(&v)) return false;

        setProp(key, PropValue{double(v)});

        return true;
    }

    bool Decoder::decodeF64Entry(Reader &r, const std::string &key) {
        double v = 0.0;
        if (!r.f64(&v)) return false;

        setProp(key, PropValue{v});

        return true;
    }

    bool Decoder::decodeStringIdEntry(Reader &r, const std::string &key) {
        uint32_t id = 0;
        if (!r.u32(&id)) return false;

        const Interned *e = internedValue(id);
        if (!e) return r.fail("SET_PROPS references an undefined string id");

        if (isClassKey(key)) {
            scratchClasses_.push_back(e->text);

            return true;
        }

        const bool colorOnPlainKey = !isColorKey(key) && std::holds_alternative<Color>(e->value);
        setProp(key, colorOnPlainKey ? PropValue{e->text} : e->value);

        return true;
    }

    bool Decoder::decodeUtf8Entry(Reader &r, const std::string &key, uint32_t shortLength) {
        uint32_t byteLen = 0;
        std::string_view bytes;
        if (!readCount(r, shortLength, &byteLen) || !r.paddedBytes(byteLen, &bytes)) return false;

        std::string text(bytes);
        if (isClassKey(key)) {
            scratchClasses_.push_back(std::move(text));

            return true;
        }

        setProp(key, isColorKey(key) ? resolveValue(text) : PropValue{std::move(text)});

        return true;
    }

    bool Decoder::decodeStringArrayEntry(Reader &r, const std::string &key, uint32_t shortCount) {
        uint32_t count = 0;
        if (!readCount(r, shortCount, &count) || !r.has(count, 4)) return false;

        const bool classes = isClassKey(key);
        if (!classes) warnIgnoredList(key);

        for (uint32_t i = 0; i < count; ++i) {
            const Interned *e = internedValue(r.peekU32(i));
            if (!e) return r.fail("STR_ARR references an undefined string id");

            if (classes) scratchClasses_.push_back(e->text);
        }
        r.skip(size_t(count) * 4);

        return true;
    }

    bool Decoder::decodeNumberArrayEntry(Reader &r, const std::string &key, uint32_t shortCount) {
        uint32_t count = 0;
        if (!readCount(r, shortCount, &count)) return false;

        r.alignTo8();
        if (!r.has(count, 8)) return false;

        if (!isNumberArrayKey(key)) warnIgnoredList(key);
        else if (count > 0) setProp(key, PropValue{packNumbers(r, count)});

        r.skip(size_t(count) * 8);

        return true;
    }
}
