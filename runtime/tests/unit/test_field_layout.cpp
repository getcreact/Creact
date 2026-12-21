#include <doctest/doctest.h>

#include "render/font_weight.h"
#include "render/measure_glyph_source.h"
#include "text_edit/field_layout.h"

#include <string>
#include <vector>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        const std::string kGrin = "\xF0\x9F\x98\x80";
        const std::string kEAcute = "\xC3\xA9";

        float emsFor(uint32_t cp) {
            if (cp == 'W') return 2.0f;

            return cp >= 'A' && cp <= 'Z' ? 0.75f : 0.5f;
        }

        class VariableGlyphs final : public MeasureGlyphSource {
        public:
            GlyphMetrics glyphMetrics(void *, float size, int, uint32_t cp) override {
                GlyphMetrics g;
                g.valid = true;
                g.advance = size * emsFor(cp);

                return g;
            }

            LineMetrics lineMetrics(void *, float size) override {
                LineMetrics m;
                m.ascent = size * 0.75f;
                m.descent = size * 0.25f;

                return m;
            }
        };

        struct Field {
            PrimitiveNode n;
            VariableGlyphs glyphs;

            explicit Field(const std::string &value, float width = 100.0f, float height = 24.0f) {
                n.type = PrimitiveType::TextInput;
                n.layout.w = width;
                n.layout.h = height;
                n.paint.fontSize = 16.0f;
                n.paint.textValue = value;
            }

            Field &multiline() {
                n.editInput().multiline = true;
                n.layout.h = 160.0f;

                return *this;
            }

            std::vector<ByteRange> lines() {
                const FieldLayout layout(n, &glyphs);
                std::vector<ByteRange> out;
                for (size_t i = 0; i < layout.lineCount(); ++i) out.push_back(layout.line(i));

                return out;
            }
        };

        bool sameRange(const ByteRange &r, size_t begin, size_t end) {
            return r.begin == begin && r.end == end;
        }
    }

    TEST_CASE("field layout: center and end alignment offset each line, start and justify do not") {
        Field f("abcd");
        f.n.paint.textAlign = TextAlign::Center;
        {
            const FieldLayout layout(f.n, &f.glyphs);
            CHECK(layout.alignOffset(0) == doctest::Approx(34.0f));
            CHECK(layout.localX(0, 0, 0.0f) == doctest::Approx(34.0f));
            CHECK(layout.hitTest(50.0f, 12.0f, f.n.editInput().edit).byte == 2);
            CHECK(layout.hitTest(10.0f, 12.0f, f.n.editInput().edit).byte == 0);
        }

        f.n.paint.textAlign = TextAlign::End;
        CHECK(FieldLayout(f.n, &f.glyphs).alignOffset(0) == doctest::Approx(68.0f));
        f.n.paint.textAlign = TextAlign::Justify;
        CHECK(FieldLayout(f.n, &f.glyphs).alignOffset(0) == 0.0f);

        Field wide("abcdefghijklmn", 40.0f);
        wide.n.paint.textAlign = TextAlign::End;
        CHECK(FieldLayout(wide.n, &wide.glyphs).alignOffset(0) == 0.0f);
    }

    TEST_CASE("field layout: without a glyph source it uses the fallback advance and metrics") {
        Field f("ab");
        const FieldLayout regular(f.n, nullptr);
        CHECK(regular.penAt(0, 1) == doctest::Approx(16.0f * 0.62f + 1.0f));
        CHECK(regular.lineWidth(0) == doctest::Approx(2.0f * (16.0f * 0.62f + 1.0f)));
        CHECK(regular.glyphHeight() == doctest::Approx(16.0f));

        f.n.paint.fontWeight = kFontWeightSemiBold;
        f.n.paint.letterSpacing = 2.0f;
        CHECK(FieldLayout(f.n, nullptr).penAt(0, 1) == doctest::Approx(16.0f * 0.72f + 1.0f + 2.0f));
    }

    TEST_CASE("field layout: letter spacing and uppercase transform change the pen position") {
        Field f("ab");
        CHECK(FieldLayout(f.n, &f.glyphs).penAt(0, 2) == doctest::Approx(16.0f));

        f.n.paint.letterSpacing = 2.0f;
        CHECK(FieldLayout(f.n, &f.glyphs).penAt(0, 2) == doctest::Approx(20.0f));

        f.n.paint.letterSpacing = 0.0f;
        f.n.paint.text.transform = TextTransformMode::Uppercase;
        CHECK(FieldLayout(f.n, &f.glyphs).penAt(0, 2) == doctest::Approx(24.0f));
    }

    TEST_CASE("field layout: a secure value maps multi-byte clusters to bullets and back") {
        Field f("a" + kEAcute + kGrin);
        f.n.editInput().secure = true;
        const FieldLayout layout(f.n, &f.glyphs);
        CHECK(layout.display() == "\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2");

        const size_t valueBytes[] = {0, 1, 3, 7};
        for (size_t i = 0; i < 4; ++i) {
            CHECK(layout.toDisplay(valueBytes[i]) == i * 3);
            CHECK(layout.toValue(i * 3) == valueBytes[i]);
        }
    }

    TEST_CASE("field layout: type=password is secure in any letter case") {
        Field f("pw");
        f.n.props.set("type", std::string("PassWord"));
        CHECK(isSecure(f.n));
        CHECK(FieldLayout(f.n, &f.glyphs).display() == "\xE2\x80\xA2\xE2\x80\xA2");
    }

    TEST_CASE("field layout: the end of a soft line belongs to the next line unless upstream, a hard break to its own") {
        Field f("aaa bbb\nccc", 40.0f);
        f.multiline();
        const FieldLayout layout(f.n, &f.glyphs);
        REQUIRE(layout.lineCount() == 3);
        CHECK(layout.softBreak(0));
        CHECK_FALSE(layout.softBreak(1));
        CHECK(sameRange(layout.line(0), 0, 4));
        CHECK(layout.lineVisualEnd(0) == 3);
        CHECK(layout.lineOf(4) == 1);
        CHECK(layout.lineOf(4, true) == 0);
        CHECK(layout.lineOf(7) == 1);
        CHECK(layout.lineOf(7, true) == 1);
        CHECK(layout.lineOf(8) == 2);
    }

    TEST_CASE("field layout: a moved word that still overflows breaks inside the word") {
        Field f("a bW", 36.0f);
        f.multiline();
        const std::vector<ByteRange> lines = f.lines();
        REQUIRE(lines.size() == 3);
        CHECK(sameRange(lines[0], 0, 2));
        CHECK(sameRange(lines[1], 2, 3));
        CHECK(sameRange(lines[2], 3, 4));

        const FieldLayout layout(f.n, &f.glyphs);
        const CaretHit endOfB = layout.hitTest(30.0f, layout.lineTop(1, 0.0f) + 1.0f, f.n.editInput().edit);
        CHECK(endOfB.byte == 3);
        CHECK(endOfB.upstream);
    }

    TEST_CASE("field layout: line widths exclude the trailing blanks of soft lines") {
        Field f("aaa bbbbb\ncc", 40.0f);
        f.multiline();
        const FieldLayout layout(f.n, &f.glyphs);
        REQUIRE(layout.lineCount() == 3);
        CHECK(layout.lineWidth(0) == doctest::Approx(24.0f));
        CHECK(layout.lineWidth(1) == doctest::Approx(40.0f));
        CHECK(layout.lineWidth(2) == doctest::Approx(16.0f));
        CHECK(layout.maxLineWidth() == doctest::Approx(40.0f));
    }

    TEST_CASE("field layout: syncEditState snaps a selection inside a cluster to its start") {
        Field f("a" + kGrin + "b");
        f.n.editInput().edit.anchor = 2;
        f.n.editInput().edit.focus = 5;
        syncEditState(f.n);
        CHECK(f.n.editInput().edit.anchor == 1);
        CHECK(f.n.editInput().edit.focus == 5);
    }
}
