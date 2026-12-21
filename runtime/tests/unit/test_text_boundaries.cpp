#include <doctest/doctest.h>

#include "text_edit/text_boundaries.h"
#include "text_edit/word_boundaries.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        const std::string kEAcute = "\xC3\xA9";
        const std::string kGrin = "\xF0\x9F\x98\x80";
        const std::string kDecomposedE = "e\xCC\x81";
        const std::string kFlagNl = "\xF0\x9F\x87\xB3\xF0\x9F\x87\xB1";
        const std::string kFamily = "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7";
    }

    TEST_CASE("text boundaries: ASCII steps one byte at a time and clamps at both ends") {
        const std::string s = "abc";
        CHECK(nextBoundary(s, 0) == 1);
        CHECK(nextBoundary(s, 3) == 3);
        CHECK(prevBoundary(s, 3) == 2);
        CHECK(prevBoundary(s, 0) == 0);
        CHECK(snapToBoundary(s, 99) == 3);
    }

    TEST_CASE("text boundaries: multi-byte UTF-8 is never split") {
        const std::string s = "a" + kEAcute + kGrin + "b";
        CHECK(nextBoundary(s, 1) == 3);
        CHECK(nextBoundary(s, 3) == 7);
        CHECK(prevBoundary(s, 7) == 3);
        CHECK(snapToBoundary(s, 2) == 1);
        CHECK(snapToBoundary(s, 5) == 3);
        CHECK(snapToBoundary(s, 6) == 3);
    }

    TEST_CASE("text boundaries: combining marks, flags and ZWJ sequences stay with their base") {
        const std::string decomposed = kDecomposedE + "x";
        CHECK(nextBoundary(decomposed, 0) == 3);
        CHECK(prevBoundary(decomposed, 3) == 0);
        CHECK(snapToBoundary(decomposed, 1) == 0);

        const std::string flags = kFlagNl + kFlagNl;
        CHECK(nextBoundary(flags, 0) == 8);
        CHECK(nextBoundary(flags, 8) == 16);
        CHECK(prevBoundary(flags, 16) == 8);
        CHECK(snapToBoundary(flags, 4) == 0);
        CHECK(snapToBoundary(flags, 12) == 8);

        CHECK(nextBoundary(kFamily, 0) == kFamily.size());
        CHECK(prevBoundary(kFamily, kFamily.size()) == 0);
        CHECK(clusterCount(kFamily + "a", kFamily.size() + 1) == 2);
    }

    TEST_CASE("text boundaries: CRLF is one character") {
        const std::string s = "a\r\nb";
        CHECK(nextBoundary(s, 1) == 3);
        CHECK(prevBoundary(s, 3) == 1);
    }

    TEST_CASE("text boundaries: a line separator never takes a combining mark") {
        const std::string s = "a\xE2\x80\xA8\xCC\x81";
        CHECK(nextBoundary(s, 1) == 4);
        CHECK(prevBoundary(s, 6) == 4);
    }

    TEST_CASE("text boundaries: UTF-16 offsets count a surrogate pair as two units and never land inside it") {
        const std::string s = "a" + kGrin + "b";
        CHECK(utf16Units(s, 0) == 0);
        CHECK(utf16Units(s, 1) == 1);
        CHECK(utf16Units(s, 5) == 3);
        CHECK(utf16Units(s, 6) == 4);

        CHECK(byteForUtf16(s, 1) == 1);
        CHECK(byteForUtf16(s, 2) == 1);
        CHECK(byteForUtf16(s, 3) == 5);
        CHECK(byteForUtf16(s, 4) == 6);
        CHECK(byteForUtf16(s, 99) == 6);
        CHECK(byteForUtf16(s, -3) == 0);

        const std::string e = "x" + kEAcute;
        CHECK(utf16Units(e, e.size()) == 2);
        CHECK(byteForUtf16(e, 2) == 3);
    }

    TEST_CASE("text boundaries: clusters map to bytes and back") {
        const std::string s = "a" + kGrin + kDecomposedE;
        CHECK(clusterCount(s, s.size()) == 3);
        CHECK(byteForCluster(s, 0) == 0);
        CHECK(byteForCluster(s, 1) == 1);
        CHECK(byteForCluster(s, 2) == 5);
        CHECK(byteForCluster(s, 3) == s.size());
        CHECK(byteForCluster(s, 9) == s.size());
    }

    TEST_CASE("text boundaries: lines end at newlines") {
        const std::string s = "one\ntwo\n\nfour";
        CHECK(lineStart(s, 0) == 0);
        CHECK(lineEnd(s, 0) == 3);
        CHECK(lineStart(s, 3) == 0);
        CHECK(lineStart(s, 4) == 4);
        CHECK(lineEnd(s, 5) == 7);
        CHECK(lineStart(s, 8) == 8);
        CHECK(lineEnd(s, 8) == 8);
        CHECK(lineEnd(s, 9) == s.size());
    }

    TEST_CASE("text boundaries: Windows word steps land on word starts, Mac steps on word ends") {
        const std::string s = "hello, big  world";
        CHECK(nextWordStart(s, 0) == 5);
        CHECK(nextWordStart(s, 5) == 7);
        CHECK(nextWordStart(s, 7) == 12);
        CHECK(nextWordStart(s, 12) == s.size());

        CHECK(nextWordEnd(s, 0) == 5);
        CHECK(nextWordEnd(s, 5) == 10);
        CHECK(nextWordEnd(s, 10) == s.size());

        CHECK(prevWordStart(s, s.size()) == 12);
        CHECK(prevWordStart(s, 12) == 7);
        CHECK(prevWordStart(s, 7) == 5);
        CHECK(prevWordStart(s, 5) == 0);
        CHECK(prevWordStart(s, 0) == 0);
    }

    TEST_CASE("text boundaries: word steps cross lines and treat non-ASCII letters as word characters") {
        const std::string s = "ab\ncd";
        CHECK(nextWordStart(s, 2) == 3);
        CHECK(prevWordStart(s, 3) == 0);

        const std::string accents = "caf" + kEAcute + " ok";
        CHECK(nextWordStart(accents, 0) == 6);
        CHECK(prevWordStart(accents, 5) == 0);
    }

    TEST_CASE("text boundaries: a double-click picks the word, the space run or one punctuation mark") {
        const std::string s = "say hi,  you";
        CHECK(wordAt(s, 1).begin == 0);
        CHECK(wordAt(s, 1).end == 3);
        CHECK(wordAt(s, 3).begin == 0);
        CHECK(wordAt(s, 3).end == 3);
        CHECK(wordAt(s, 6).begin == 6);
        CHECK(wordAt(s, 6).end == 7);
        CHECK(wordAt(s, 8).begin == 7);
        CHECK(wordAt(s, 8).end == 9);
        CHECK(wordAt(s, s.size()).begin == 9);
        CHECK(wordAt(s, s.size()).end == s.size());
        CHECK(wordAt("", 0).end == 0);
    }

    TEST_CASE("text boundaries: control characters are stripped, newlines and tabs only when asked") {
        CHECK(stripControls("a\rb\nc\td\x7f", false, false) == "abcd");
        CHECK(stripControls("a\nb\tc", true, false) == "a\nbc");
        CHECK(stripControls("a\nb\tc", false, true) == "ab\tc");
        CHECK(stripControls("\r", false, false).empty());
        CHECK(stripControls(kEAcute, false, false) == kEAcute);
        CHECK(normalizeNewlines("a\r\nb\rc\n") == "a\nb\nc\n");
    }
}
