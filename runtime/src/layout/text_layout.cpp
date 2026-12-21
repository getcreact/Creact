#include "layout/text_layout.h"

#include "layout/text_char_advances.h"
#include "layout/text_collapse.h"
#include "layout/text_line_boxes.h"
#include "layout/text_line_breaking.h"
#include "layout/text_run_metrics.h"
#include "layout/text_style_of.h"

#include <yoga/Yoga.h>

#include <vector>

namespace creact {
    namespace {
        std::string displayText(const std::string &text, const TextStyle &s) {
            if (s.plain) return transformText(text, s.transform);

            return transformText(collapseWhiteSpace(text, s.whiteSpace), s.transform);
        }

        std::vector<TextStyle> stylesOfRuns(const TextStyle &s) {
            std::vector<TextStyle> styles;
            styles.reserve(s.runs.size());
            for (const TextRunStyle &run: s.runs) styles.push_back(textStyleOfRun(run, s.whiteSpace));

            return styles;
        }

        std::vector<RunFont> fontsOfRuns(MeasureGlyphSource *glyphs, void *baseFont,
                                         const std::vector<TextStyle> &runStyles) {
            std::vector<RunFont> fonts;
            fonts.reserve(runStyles.size());
            for (const TextStyle &rs: runStyles) {
                void *font = fonts.empty() ? baseFont : textFontHandle(glyphs, rs);
                fonts.push_back(RunFont{glyphs, font, rs});
            }

            return fonts;
        }

        void prepare(MeasureGlyphSource *glyphs, void *font, const std::string &text, const TextStyle &s,
                     TextLayoutResult &out) {
            const bool runs = !s.runs.empty() && !s.plain;
            std::vector<TextRunSegment> runEnds;
            std::vector<TextStyle> runStyles;
            std::vector<RunFont> fonts;
            if (runs) {
                displayWithRuns(text, s, out.display, runEnds);
                runStyles = stylesOfRuns(s);
                fonts = fontsOfRuns(glyphs, font, runStyles);
            } else {
                out.display = displayText(text, s);
                fonts.push_back(RunFont{glyphs, font, s});
            }

            measureTextChars(s, fonts, runEnds, out);
            out.hyphenAdvance = fonts[0].glyph(kHyphenCp) + s.letterSpacing;
            out.ellipsisAdvance = fonts[0].glyph(kEllipsisCp) + s.letterSpacing;
            out.tabWidth = tabWidthOf(RunFont{glyphs, font, s});
            out.runMetrics.clear();
            out.height = 0.0f;
            if (runs) measureTextRuns(s, fonts, out);
        }

        bool preparedWith(const TextLayoutCache &cache, const MeasureGlyphSource *glyphs, const void *font) {
            return cache.prepared && cache.glyphs == glyphs && cache.font == font;
        }

        void prepareCache(MeasureGlyphSource *glyphs, void *font, const std::string &text, const TextStyle &style,
                          TextLayoutCache &cache) {
            prepare(glyphs, font, text, style, cache.result);
            cache.prepared = true;
            cache.laidOut = false;
            ++cache.generation;
            cache.source = text;
            cache.style = style;
            cache.glyphs = glyphs;
            cache.font = font;
        }

        void breakCachedLines(TextLayoutCache &cache, float maxWidth) {
            if (cache.laidOut && cache.maxWidth == maxWidth) return;

            breakTextLines(cache.result, cache.style, maxWidth);
            stackTextLineBoxes(cache.result);
            ++cache.generation;
            cache.laidOut = true;
            cache.maxWidth = maxWidth;
        }

        bool settled(const PrimitiveNode &n) {
            return n.yoga && !YGNodeIsDirty(n.yoga);
        }

        bool stampedCurrent(const PrimitiveNode &n, const TextCaches &caches) {
            return caches.layout.revision == caches.revision && settled(n);
        }

        void relayoutNodeText(MeasureGlyphSource *glyphs, const PrimitiveNode &n, float maxWidth, TextCaches &caches) {
            layoutText(glyphs, n.paint.textValue, textStyleOf(n.paint), maxWidth, caches.layout);
            caches.layout.revision = settled(n) ? caches.revision : 0;
        }
    }

    const TextLayoutResult &layoutText(MeasureGlyphSource *glyphs, const std::string &text, const TextStyle &style,
                                       float maxWidth, TextLayoutCache &cache) {
        void *font = textFontHandle(glyphs, style);
        if (!preparedWith(cache, glyphs, font) || !(cache.style == style) || cache.source != text) {
            prepareCache(glyphs, font, text, style, cache);
        }

        breakCachedLines(cache, maxWidth);

        return cache.result;
    }

    const TextLayoutCache &layoutNodeText(MeasureGlyphSource *glyphs, const PrimitiveNode &n, float maxWidth) {
        TextCaches &caches = n.textCaches();
        TextLayoutCache &cache = caches.layout;
        if (!stampedCurrent(n, caches)) {
            relayoutNodeText(glyphs, n, maxWidth, caches);

            return cache;
        }

        void *font = textFontHandle(glyphs, cache.style);
        if (!preparedWith(cache, glyphs, font)) prepareCache(glyphs, font, n.paint.textValue, cache.style, cache);

        breakCachedLines(cache, maxWidth);

        return cache;
    }
}
