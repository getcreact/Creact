#include <doctest/doctest.h>

#include "text_edit/edit_history.h"

#include <string>

namespace creact::test {
    using namespace creact::text_edit;

    namespace {
        EditStep typed(size_t at, const std::string &text) {
            const size_t after = at + text.size();

            return {at, {}, text, at, at, after, after};
        }

        EditStep erased(size_t at, const std::string &text, size_t caretBefore) {
            return {at, text, {}, caretBefore, caretBefore, at, at};
        }

        void typeEach(EditHistory &history, size_t at, const std::string &text, double &nowMs) {
            for (char c: text) {
                history.record(EditKind::Typing, typed(at++, std::string(1, c)), nowMs);
                nowMs += 50.0;
            }
        }

        std::string undoneText(EditHistory &history) {
            const EditStep *step = history.undo();

            return step ? step->inserted : "<nothing to undo>";
        }

        std::string redoneText(EditHistory &history) {
            const EditStep *step = history.redo();

            return step ? step->inserted : "<nothing to redo>";
        }

        size_t countSteps(EditHistory &history) {
            size_t count = 0;
            while (history.undo()) ++count;

            return count;
        }
    }

    TEST_CASE("edit history: consecutive typing is one step that spans the whole run") {
        EditHistory history;
        double now = 0.0;
        typeEach(history, 3, "abc", now);

        const EditStep *step = history.undo();
        REQUIRE(step);
        CHECK(step->at == 3);
        CHECK(step->inserted == "abc");
        CHECK(step->removed.empty());
        CHECK(step->anchorBefore == 3);
        CHECK(step->focusBefore == 3);
        CHECK(step->anchorAfter == 6);
        CHECK(step->focusAfter == 6);
        CHECK_FALSE(history.undo());
    }

    TEST_CASE("edit history: a pause longer than a second starts a new step") {
        EditHistory history;
        history.record(EditKind::Typing, typed(0, "a"), 0.0);
        history.record(EditKind::Typing, typed(1, "b"), 1000.0);
        history.record(EditKind::Typing, typed(2, "c"), 2001.0);

        CHECK(undoneText(history) == "c");
        CHECK(undoneText(history) == "ab");
        CHECK_FALSE(history.undo());
    }

    TEST_CASE("edit history: each word is its own step, trailing spaces included") {
        EditHistory history;
        double now = 0.0;
        typeEach(history, 0, "one  two\tthree\r\nfour", now);

        CHECK(undoneText(history) == "four");
        CHECK(undoneText(history) == "three\r\n");
        CHECK(undoneText(history) == "two\t");
        CHECK(undoneText(history) == "one  ");
        CHECK_FALSE(history.undo());
    }

    TEST_CASE("edit history: sealing, a caret jump or another kind of edit starts a new step") {
        EditHistory sealed;
        sealed.record(EditKind::Typing, typed(0, "a"), 0.0);
        sealed.seal();
        sealed.record(EditKind::Typing, typed(1, "b"), 10.0);
        CHECK(countSteps(sealed) == 2);

        EditHistory jumped;
        jumped.record(EditKind::Typing, typed(0, "a"), 0.0);
        jumped.record(EditKind::Typing, typed(5, "b"), 10.0);
        CHECK(countSteps(jumped) == 2);

        EditHistory mixed;
        mixed.record(EditKind::Typing, typed(0, "ab"), 0.0);
        mixed.record(EditKind::DeleteBackward, erased(1, "b", 2), 10.0);
        mixed.record(EditKind::Typing, typed(1, "c"), 20.0);
        CHECK(countSteps(mixed) == 3);
    }

    TEST_CASE("edit history: typing over a selection keeps the removed text and merges what follows") {
        EditHistory history;
        history.record(EditKind::Typing, {2, "xyz", "a", 2, 5, 3, 3}, 0.0);
        history.record(EditKind::Typing, typed(3, "b"), 10.0);

        const EditStep *step = history.undo();
        REQUIRE(step);
        CHECK(step->removed == "xyz");
        CHECK(step->inserted == "ab");
        CHECK(step->anchorBefore == 2);
        CHECK(step->focusBefore == 5);
        CHECK(step->focusAfter == 4);
    }

    TEST_CASE("edit history: a run of Backspace merges backwards, a run of Delete merges forwards") {
        EditHistory backward;
        backward.record(EditKind::DeleteBackward, erased(4, "d", 5), 0.0);
        backward.record(EditKind::DeleteBackward, erased(3, "c", 4), 10.0);
        backward.record(EditKind::DeleteBackward, erased(1, "ab", 3), 20.0);
        const EditStep *back = backward.undo();
        REQUIRE(back);
        CHECK(back->at == 1);
        CHECK(back->removed == "abcd");
        CHECK(back->focusBefore == 5);
        CHECK(back->focusAfter == 1);
        CHECK_FALSE(backward.undo());

        EditHistory forward;
        forward.record(EditKind::DeleteForward, erased(2, "c", 2), 0.0);
        forward.record(EditKind::DeleteForward, erased(2, "de", 2), 10.0);
        const EditStep *fwd = forward.undo();
        REQUIRE(fwd);
        CHECK(fwd->at == 2);
        CHECK(fwd->removed == "cde");
        CHECK_FALSE(forward.undo());

        EditHistory gap;
        gap.record(EditKind::DeleteBackward, erased(4, "d", 5), 0.0);
        gap.record(EditKind::DeleteBackward, erased(1, "b", 2), 10.0);
        CHECK(countSteps(gap) == 2);
    }

    TEST_CASE("edit history: a discrete edit never merges, before or after") {
        EditHistory history;
        history.record(EditKind::Discrete, typed(0, "paste"), 0.0);
        history.record(EditKind::Discrete, typed(5, "more"), 10.0);
        history.record(EditKind::Typing, typed(9, "a"), 20.0);

        CHECK(countSteps(history) == 3);
    }

    TEST_CASE("edit history: undo and redo walk the steps in order and stop at both ends") {
        EditHistory history;
        history.record(EditKind::Discrete, typed(0, "a"), 0.0);
        history.record(EditKind::Discrete, typed(1, "b"), 10.0);

        CHECK_FALSE(history.redo());
        CHECK(undoneText(history) == "b");
        CHECK(undoneText(history) == "a");
        CHECK_FALSE(history.undo());
        CHECK(redoneText(history) == "a");
        CHECK(redoneText(history) == "b");
        CHECK_FALSE(history.redo());
    }

    TEST_CASE("edit history: typing after a redo starts a new step") {
        EditHistory history;
        history.record(EditKind::Typing, typed(0, "a"), 0.0);
        history.undo();
        history.redo();
        history.record(EditKind::Typing, typed(1, "b"), 10.0);

        CHECK(countSteps(history) == 2);
    }

    TEST_CASE("edit history: a new edit after undo drops the redo side") {
        EditHistory history;
        history.record(EditKind::Discrete, typed(0, "a"), 0.0);
        history.record(EditKind::Discrete, typed(1, "b"), 10.0);
        history.undo();
        history.record(EditKind::Discrete, typed(1, "c"), 20.0);

        CHECK_FALSE(history.redo());
        CHECK(undoneText(history) == "c");
        CHECK(undoneText(history) == "a");
        CHECK_FALSE(history.undo());
    }

    TEST_CASE("edit history: only the newest 200 steps are kept") {
        EditHistory history;
        for (size_t i = 0; i < 205; ++i) history.record(EditKind::Discrete, typed(i, "x"), double(i));

        const EditStep *newest = history.undo();
        REQUIRE(newest);
        CHECK(newest->at == 204);
        CHECK(countSteps(history) == 199);

        history.redo();
        history.undo();
        CHECK_FALSE(history.undo());
        const EditStep *oldest = history.redo();
        REQUIRE(oldest);
        CHECK(oldest->at == 5);
    }

    TEST_CASE("edit history: clear forgets every step") {
        EditHistory history;
        history.record(EditKind::Typing, typed(0, "abc"), 0.0);
        history.clear();

        CHECK(history.empty());
        CHECK_FALSE(history.undo());
        CHECK_FALSE(history.redo());
    }
}
