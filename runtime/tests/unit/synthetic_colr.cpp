#include "synthetic_colr.h"

#include "synthetic_font.h"

#include <cmath>
#include <variant>

namespace creact::test {
    using PaintTarget = std::variant<PaintPtr, std::vector<uint8_t>>;

    struct PaintLink {
        size_t field = 0;
        PaintTarget target;
    };

    struct Paint {
        std::vector<uint8_t> record;
        std::vector<PaintLink> links;
    };

    namespace {
        constexpr uint32_t kHeaderSize = 34;
        constexpr uint32_t kNoVariation = 0xFFFFFFFF;

        uint32_t f2dot14(float v) {
            return uint32_t(uint16_t(int16_t(std::lround(v * 16384.0f))));
        }

        uint32_t angle(float degrees) {
            return f2dot14(degrees / 180.0f);
        }

        uint32_t biasedAngle(float degrees) {
            return angle(degrees - 180.0f);
        }

        uint32_t fixed(float v) {
            return uint32_t(int32_t(std::lround(v * 65536.0f)));
        }

        BigEndian &u24(BigEndian &out, uint32_t v) {
            out.b.push_back(uint8_t(v >> 16));

            return out.u16(v & 0xFFFF);
        }

        BigEndian &point(BigEndian &out, FontPoint p) {
            return out.i16(p.x).i16(p.y);
        }

        std::vector<uint8_t> colorLine(const ColorLineSpec &spec, bool variable) {
            BigEndian t;
            t.b.push_back(uint8_t(spec.extend));
            t.u16(uint32_t(spec.stops.size()));
            for (const ColorStopSpec &s: spec.stops) {
                t.u16(f2dot14(s.offset)).u16(s.palette).u16(f2dot14(s.alpha));
                if (variable) t.u32(kNoVariation);
            }

            return t.b;
        }

        PaintPtr linked(BigEndian record, std::vector<PaintLink> links) {
            return std::make_shared<const Paint>(Paint{std::move(record.b), std::move(links)});
        }

        BigEndian header(uint8_t format) {
            BigEndian t;
            t.b.push_back(format);

            return t;
        }

        BigEndian childHeader(uint8_t format) {
            BigEndian t = header(format);

            return u24(t, 0);
        }

        PaintPtr withChild(BigEndian record, PaintPtr child) {
            return linked(std::move(record), {{1, std::move(child)}});
        }

        PaintPtr gradient(uint8_t format, const ColorLineSpec &colors, BigEndian geometry, bool variable) {
            BigEndian t = childHeader(format);
            t.raw(geometry.b);
            if (variable) t.u32(kNoVariation);

            return linked(std::move(t), {{1, colorLine(colors, variable)}});
        }

        BigEndian linearGeometry(const LinearSpec &g) {
            BigEndian t;
            point(t, g.p0);
            point(t, g.p1);
            point(t, g.p2);

            return t;
        }

        class ColrWriter {
        public:
            explicit ColrWriter(BigEndian &out) : out_(out) {}

            size_t emit(const PaintTarget &target);

        private:
            size_t emitPaint(const Paint &paint);

            void patch24(size_t at, size_t value);

            BigEndian &out_;
        };

        size_t ColrWriter::emit(const PaintTarget &target) {
            if (const auto *paint = std::get_if<PaintPtr>(&target)) return emitPaint(**paint);

            const size_t at = out_.b.size();
            out_.raw(std::get<std::vector<uint8_t>>(target));

            return at;
        }

        size_t ColrWriter::emitPaint(const Paint &paint) {
            const size_t at = out_.b.size();
            out_.raw(paint.record);
            for (const PaintLink &link: paint.links) patch24(at + link.field, emit(link.target) - at);

            return at;
        }

        void ColrWriter::patch24(size_t at, size_t value) {
            out_.b[at] = uint8_t(value >> 16);
            out_.b[at + 1] = uint8_t(value >> 8);
            out_.b[at + 2] = uint8_t(value);
        }

        uint32_t baseListSize(const ColrV1Spec &spec) {
            return 4 + uint32_t(spec.bases.size()) * 6;
        }

        uint32_t layerListSize(const ColrV1Spec &spec) {
            return 4 + uint32_t(spec.layers.size()) * 4;
        }

        void writeClipList(BigEndian &t, const ColrV1Spec &spec) {
            const uint32_t records = 5 + uint32_t(spec.clips.size()) * 7;
            t.b.push_back(1);
            t.u32(uint32_t(spec.clips.size()));
            for (size_t i = 0; i < spec.clips.size(); ++i) {
                t.u16(spec.clips[i].first).u16(spec.clips[i].last);
                u24(t, records + uint32_t(i) * 9);
            }
            for (const ClipSpec &c: spec.clips) {
                t.b.push_back(1);
                t.i16(c.xMin).i16(c.yMin).i16(c.xMax).i16(c.yMax);
            }
        }

        void patch32(BigEndian &t, size_t at, uint32_t value) {
            for (int i = 0; i < 4; ++i) t.b[at + size_t(i)] = uint8_t(value >> (24 - 8 * i));
        }
    }

    PaintPtr layersPaint(uint8_t count, uint32_t first) {
        BigEndian t = header(1);
        t.b.push_back(count);
        t.u32(first);

        return linked(std::move(t), {});
    }

    PaintPtr solidPaint(uint16_t palette, float alpha) {
        BigEndian t = header(2);
        t.u16(palette).u16(f2dot14(alpha));

        return linked(std::move(t), {});
    }

    PaintPtr varSolidPaint(uint16_t palette, float alpha) {
        BigEndian t = header(3);
        t.u16(palette).u16(f2dot14(alpha)).u32(kNoVariation);

        return linked(std::move(t), {});
    }

    PaintPtr linearPaint(const ColorLineSpec &colors, const LinearSpec &geometry) {
        return gradient(4, colors, linearGeometry(geometry), false);
    }

    PaintPtr varLinearPaint(const ColorLineSpec &colors, const LinearSpec &geometry) {
        return gradient(5, colors, linearGeometry(geometry), true);
    }

    PaintPtr radialPaint(const ColorLineSpec &colors, const RadialSpec &geometry) {
        BigEndian t;
        point(t, geometry.c0).u16(uint32_t(geometry.r0));
        point(t, geometry.c1).u16(uint32_t(geometry.r1));

        return gradient(6, colors, std::move(t), false);
    }

    PaintPtr sweepPaint(const ColorLineSpec &colors, const SweepSpec &geometry) {
        BigEndian t;
        point(t, geometry.center).u16(biasedAngle(geometry.startDegrees)).u16(biasedAngle(geometry.endDegrees));

        return gradient(8, colors, std::move(t), false);
    }

    PaintPtr glyphPaint(uint16_t glyph, PaintPtr child) {
        BigEndian t = childHeader(10);
        t.u16(glyph);

        return withChild(std::move(t), std::move(child));
    }

    PaintPtr colrGlyphPaint(uint16_t glyph) {
        BigEndian t = header(11);
        t.u16(glyph);

        return linked(std::move(t), {});
    }

    PaintPtr transformPaint(const float (&matrix)[6], PaintPtr child) {
        BigEndian affine;
        for (float v: matrix) affine.u32(fixed(v));
        BigEndian t = childHeader(12);
        u24(t, 0);

        return linked(std::move(t), {{1, std::move(child)}, {4, std::move(affine.b)}});
    }

    PaintPtr translatePaint(int dx, int dy, PaintPtr child) {
        BigEndian t = childHeader(14);
        t.i16(dx).i16(dy);

        return withChild(std::move(t), std::move(child));
    }

    PaintPtr varTranslatePaint(int dx, int dy, PaintPtr child) {
        BigEndian t = childHeader(15);
        t.i16(dx).i16(dy).u32(kNoVariation);

        return withChild(std::move(t), std::move(child));
    }

    PaintPtr scalePaint(float sx, float sy, PaintPtr child) {
        BigEndian t = childHeader(16);
        t.u16(f2dot14(sx)).u16(f2dot14(sy));

        return withChild(std::move(t), std::move(child));
    }

    PaintPtr rotatePaint(float degrees, PaintPtr child) {
        BigEndian t = childHeader(24);
        t.u16(angle(degrees));

        return withChild(std::move(t), std::move(child));
    }

    PaintPtr rotateAroundPaint(float degrees, FontPoint center, PaintPtr child) {
        BigEndian t = childHeader(26);
        t.u16(angle(degrees));
        point(t, center);

        return withChild(std::move(t), std::move(child));
    }

    PaintPtr skewPaint(float xDegrees, float yDegrees, PaintPtr child) {
        BigEndian t = childHeader(28);
        t.u16(angle(xDegrees)).u16(angle(yDegrees));

        return withChild(std::move(t), std::move(child));
    }

    PaintPtr compositePaint(PaintPtr source, uint8_t mode, PaintPtr backdrop) {
        BigEndian t = childHeader(32);
        t.b.push_back(mode);
        u24(t, 0);

        return linked(std::move(t), {{1, std::move(source)}, {5, std::move(backdrop)}});
    }

    PaintPtr rawPaint(std::vector<uint8_t> record) {
        return std::make_shared<const Paint>(Paint{std::move(record), {}});
    }

    std::vector<uint8_t> colrV1(const ColrV1Spec &spec) {
        const uint32_t baseList = kHeaderSize;
        const uint32_t layerList = baseList + baseListSize(spec);
        const uint32_t clipList = layerList + layerListSize(spec);
        BigEndian t;
        t.u16(1).u16(0).u32(0).u32(0).u16(0);
        t.u32(baseList).u32(layerList).u32(spec.clips.empty() ? 0 : clipList).u32(0).u32(0);
        t.u32(uint32_t(spec.bases.size()));
        for (const BasePaint &base: spec.bases) t.u16(base.glyph).u32(0);
        t.u32(uint32_t(spec.layers.size()));
        for (size_t i = 0; i < spec.layers.size(); ++i) t.u32(0);
        if (!spec.clips.empty()) writeClipList(t, spec);

        ColrWriter writer(t);
        for (size_t i = 0; i < spec.bases.size(); ++i) {
            patch32(t, baseList + 4 + i * 6 + 2, uint32_t(writer.emit(spec.bases[i].paint) - baseList));
        }
        for (size_t i = 0; i < spec.layers.size(); ++i) {
            patch32(t, layerList + 4 + i * 4, uint32_t(writer.emit(spec.layers[i]) - layerList));
        }

        return t.b;
    }

    std::vector<uint8_t> cpal(const std::vector<Bgra> &colors) {
        const auto count = uint32_t(colors.size());
        BigEndian t;
        t.u16(0).u16(count).u16(1).u16(count).u32(14).u16(0);
        for (const Bgra &c: colors) t.raw(std::vector<uint8_t>{c.b, c.g, c.r, c.a});

        return t.b;
    }
}
