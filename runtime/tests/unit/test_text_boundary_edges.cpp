#include <doctest/doctest.h>

#include "text_edit/text_boundaries.h"
#include "text_edit/word_boundaries.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        const std::string kFlagNl = "\xF0\x9F\x87\xB3\xF0\x9F\x87\xB1";
        const std::string kRegionalN = "\xF0\x9F\x87\xB3";
        const std::string kHeartEmoji = "\xE2\x9D\xA4\xEF\xB8\x8F";
        const std::string kThumbsUpMediumSkin = "\xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD";
        const std::string kFlagEngland = "\xF0\x9F\x8F\xB4\xF3\xA0\x81\xA7\xF3\xA0\x81\xA2\xF3\xA0\x81\xA5"
                                         "\xF3\xA0\x81\xAE\xF3\xA0\x81\xA7\xF3\xA0\x81\xBF";
        const std::string kDevanagariKi = "\xE0\xA4\x95\xE0\xA4\xBF";
        const std::string kArabicBehFatha = "\xD8\xA8\xD9\x8E";
        const std::string kZeroWidthJoiner = "\xE2\x80\x8D";
        const std::string kZeroWidthNonJoiner = "\xE2\x80\x8C";
        const std::string kCombiningAcute = "\xCC\x81";
        const std::string kRightSingleQuote = "\xE2\x80\x99";
        const std::string kNihongo = "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E";
        const std::string kIdeographicFullStop = "\xE3\x80\x82";

        void checkRange(ByteRange range, size_t begin, size_t end) {
            CHECK(range.begin == begin);
            CHECK(range.end == end);
        }
    }

    TEST_CASE("text boundaries: an empty string has one boundary at zero") {
        CHECK(snapToBoundary("", 5) == 0);
        CHECK(nextBoundary("", 0) == 0);
        CHECK(prevBoundary("", 0) == 0);
        CHECK(clusterCount("", 0) == 0);
        CHECK(byteForCluster("", 3) == 0);
        CHECK(utf16Units("", 0) == 0);
        CHECK(byteForUtf16("", 2) == 0);
        CHECK(lineStart("", 4) == 0);
        CHECK(lineEnd("", 4) == 0);
        CHECK(nextWordStart("", 0) == 0);
        CHECK(nextWordEnd("", 0) == 0);
        CHECK(prevWordStart("", 0) == 0);
        checkRange(wordAt("", 0), 0, 0);
    }

    TEST_CASE("text boundaries: offsets past the end clamp to the end") {
        const std::string s = "ab\ncd";
        CHECK(nextBoundary(s, 99) == s.size());
        CHECK(prevBoundary(s, 99) == 4);
        CHECK(clusterCount(s, 99) == 5);
        CHECK(utf16Units(s, 99) == 5);
        CHECK(lineStart(s, 99) == 3);
        CHECK(lineEnd(s, 99) == s.size());
        CHECK(nextWordStart(s, 99) == s.size());
        CHECK(prevWordStart(s, 99) == 3);
        checkRange(wordAt(s, 99), 3, 5);
    }

    TEST_CASE("text boundaries: regional indicators pair up from the start of their run") {
        const std::string s = kFlagNl + kRegionalN;
        CHECK(nextBoundary(s, 0) == 8);
        CHECK(nextBoundary(s, 8) == 12);
        CHECK(prevBoundary(s, 12) == 8);
        CHECK(prevBoundary(s, 8) == 0);
        CHECK(snapToBoundary(s, 10) == 8);
        CHECK(clusterCount(s, s.size()) == 2);

        const std::string afterMark = kRegionalN + kCombiningAcute + kRegionalN;
        CHECK(nextBoundary(afterMark, 0) == 6);
        CHECK(prevBoundary(afterMark, afterMark.size()) == 6);
    }

    TEST_CASE("text boundaries: variation selectors, skin tones and tag sequences stay with their emoji") {
        CHECK(nextBoundary(kHeartEmoji, 0) == kHeartEmoji.size());
        CHECK(prevBoundary(kHeartEmoji, kHeartEmoji.size()) == 0);

        CHECK(nextBoundary(kThumbsUpMediumSkin, 0) == 8);
        CHECK(snapToBoundary(kThumbsUpMediumSkin, 5) == 0);
        CHECK(utf16Units(kThumbsUpMediumSkin, 8) == 4);
        CHECK(byteForUtf16(kThumbsUpMediumSkin, 2) == 0);
        CHECK(utf16PrefixBytes(kThumbsUpMediumSkin, 1) == 0);
        CHECK(utf16PrefixBytes(kThumbsUpMediumSkin, 3) == 4);

        CHECK(nextBoundary(kFlagEngland, 0) == kFlagEngland.size());
        CHECK(prevBoundary(kFlagEngland, kFlagEngland.size()) == 0);
    }

    TEST_CASE("text boundaries: marks of Devanagari, Arabic and zero width non-joiners join the letter before") {
        CHECK(nextBoundary(kDevanagariKi, 0) == kDevanagariKi.size());
        CHECK(nextBoundary(kArabicBehFatha, 0) == kArabicBehFatha.size());

        const std::string s = "a" + kZeroWidthNonJoiner + "b";
        CHECK(nextBoundary(s, 0) == 4);
        CHECK(nextBoundary(s, 4) == 5);
    }

    TEST_CASE("text boundaries: control characters and newlines never join a cluster") {
        const std::string markAfterNewline = "\n" + kCombiningAcute;
        CHECK(nextBoundary(markAfterNewline, 0) == 1);
        CHECK(prevBoundary(markAfterNewline, markAfterNewline.size()) == 1);

        const std::string newlineAfterJoiner = "a" + kZeroWidthJoiner + "\nb";
        CHECK(nextBoundary(newlineAfterJoiner, 0) == 4);
        CHECK(nextBoundary(newlineAfterJoiner, 4) == 5);
        CHECK(prevBoundary(newlineAfterJoiner, 5) == 4);
        CHECK(lineStart(newlineAfterJoiner, 5) == 5);

        const std::string markAfterTab = "\t" + kCombiningAcute;
        CHECK(nextBoundary(markAfterTab, 0) == 1);

        const std::string crlf = "a\r\nb";
        CHECK(snapToBoundary(crlf, 2) == 1);
        CHECK(clusterCount(crlf, crlf.size()) == 3);
    }

    TEST_CASE("text boundaries: each invalid UTF-8 byte is a character of its own") {
        const std::string stray = "a\x80\x80"
                                  "b";
        CHECK(nextBoundary(stray, 0) == 1);
        CHECK(nextBoundary(stray, 1) == 2);
        CHECK(nextBoundary(stray, 2) == 3);
        CHECK(prevBoundary(stray, 3) == 2);
        CHECK(snapToBoundary(stray, 2) == 2);
        CHECK(utf16Units(stray, stray.size()) == 4);

        const std::string truncated = "a\xE2\x82";
        CHECK(nextBoundary(truncated, 1) == 2);
        CHECK(nextBoundary(truncated, 2) == 3);
        CHECK(prevBoundary(truncated, 3) == 2);
        CHECK(snapToBoundary(truncated, 2) == 2);
        CHECK(utf16Units(truncated, 3) == 3);

        const std::string overlong = "\xC0\xAF";
        CHECK(nextBoundary(overlong, 0) == 1);
        CHECK(clusterCount(overlong, 2) == 2);

        const std::string euroThenStray = "\xE2\x82\xAC\x80";
        CHECK(prevBoundary(euroThenStray, 4) == 3);
        CHECK(prevBoundary(euroThenStray, 3) == 0);
        CHECK(snapToBoundary(euroThenStray, 2) == 0);
    }

    TEST_CASE("text boundaries: apostrophes and periods inside a word or number keep it whole") {
        const std::string s = "don't stop";
        checkRange(wordAt(s, 1), 0, 5);
        checkRange(wordAt(s, 3), 0, 5);
        CHECK(nextWordStart(s, 0) == 6);
        CHECK(nextWordEnd(s, 0) == 5);
        CHECK(prevWordStart(s, 5) == 0);

        const std::string curly = "it" + kRightSingleQuote + "s";
        checkRange(wordAt(curly, 0), 0, curly.size());

        const std::string numbers = "3.14 and 1,000";
        checkRange(wordAt(numbers, 1), 0, 4);
        checkRange(wordAt(numbers, 10), 9, 14);

        checkRange(wordAt("example.com", 0), 0, 11);
    }

    TEST_CASE("text boundaries: punctuation at a word edge stays punctuation") {
        checkRange(wordAt("end. Next", 3), 3, 4);
        checkRange(wordAt("a,b", 1), 1, 2);
        checkRange(wordAt("a..b", 1), 1, 2);
        checkRange(wordAt("'quoted'", 0), 0, 1);

        const std::string dashes = "a--b";
        CHECK(nextWordStart(dashes, 0) == 1);
        CHECK(nextWordStart(dashes, 1) == 3);
        CHECK(prevWordStart(dashes, 3) == 1);
        checkRange(wordAt(dashes, 1), 1, 2);
    }

    TEST_CASE("text boundaries: each newline is a word step and selects nothing") {
        const std::string s = "a\n\nb";
        CHECK(nextWordStart(s, 1) == 2);
        CHECK(nextWordStart(s, 2) == 3);
        CHECK(prevWordStart(s, 3) == 0);
        checkRange(wordAt(s, 2), 2, 2);
    }

    TEST_CASE("text boundaries: CJK runs are one word and split at CJK punctuation") {
        const std::string s = kNihongo + " ok";
        checkRange(wordAt(s, 3), 0, 9);
        CHECK(nextWordStart(s, 0) == 10);

        const std::string sentence = kNihongo.substr(0, 6) + kIdeographicFullStop + kNihongo.substr(6);
        CHECK(nextWordStart(sentence, 0) == 6);
        CHECK(nextWordStart(sentence, 6) == 9);
        checkRange(wordAt(sentence, 6), 6, 9);
    }

    TEST_CASE("text boundaries: newline cleanup turns every line break into one LF") {
        CHECK(normalizeNewlines("\r\r\n") == "\n\n");
        CHECK(normalizeNewlines("").empty());
        CHECK(stripControls("a\x1b[0mb", true, true) == "a[0mb");
    }
}
