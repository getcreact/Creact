#include "text_edit/edit_history.h"

#include "core/ascii.h"

#include <string_view>
#include <utility>

namespace creact::text_edit {
    namespace {
        constexpr double kPauseMs = 1000.0;
        constexpr size_t kMaxSteps = 200;

        bool startsWord(std::string_view before, std::string_view typed) {
            return !before.empty() && isAsciiSpace(before.back()) && !isAsciiSpace(typed.front());
        }

        bool isPureDelete(const EditStep &step) {
            return step.inserted.empty();
        }

        bool continuesTyping(const EditStep &last, const EditStep &step) {
            return step.removed.empty() && !step.inserted.empty() && step.at == last.at + last.inserted.size() &&
                   !startsWord(last.inserted, step.inserted);
        }

        bool continuesDeleteBackward(const EditStep &last, const EditStep &step) {
            return isPureDelete(last) && isPureDelete(step) && step.at + step.removed.size() == last.at;
        }

        bool continuesDeleteForward(const EditStep &last, const EditStep &step) {
            return isPureDelete(last) && isPureDelete(step) && step.at == last.at;
        }

        bool continuesStep(EditKind kind, const EditStep &last, const EditStep &step) {
            switch (kind) {
                case EditKind::Typing: return continuesTyping(last, step);
                case EditKind::DeleteBackward: return continuesDeleteBackward(last, step);
                case EditKind::DeleteForward: return continuesDeleteForward(last, step);
                case EditKind::Discrete: return false;
            }

            return false;
        }

        void extendStep(EditKind kind, EditStep &last, const EditStep &step) {
            if (kind == EditKind::DeleteBackward) {
                last.at = step.at;
                last.removed.insert(0, step.removed);
            } else {
                last.removed += step.removed;
                last.inserted += step.inserted;
            }

            last.anchorAfter = step.anchorAfter;
            last.focusAfter = step.focusAfter;
        }
    }

    bool EditHistory::isOpenFor(EditKind kind, double nowMs) const {
        return open_ && kind == lastKind_ && done_ == steps_.size() && !steps_.empty() && nowMs - lastMs_ <= kPauseMs;
    }

    bool EditHistory::merge(EditKind kind, const EditStep &step) {
        EditStep &last = steps_.back();
        if (!continuesStep(kind, last, step)) return false;

        extendStep(kind, last, step);

        return true;
    }

    void EditHistory::append(EditStep step) {
        steps_.resize(done_);
        steps_.push_back(std::move(step));
        if (steps_.size() > kMaxSteps) steps_.erase(steps_.begin());

        done_ = steps_.size();
    }

    void EditHistory::record(EditKind kind, EditStep step, double nowMs) {
        const bool open = isOpenFor(kind, nowMs);
        lastKind_ = kind;
        lastMs_ = nowMs;
        open_ = kind != EditKind::Discrete;
        if (open && merge(kind, step)) return;

        append(std::move(step));
    }

    const EditStep *EditHistory::undo() {
        open_ = false;

        return done_ > 0 ? &steps_[--done_] : nullptr;
    }

    const EditStep *EditHistory::redo() {
        open_ = false;

        return done_ < steps_.size() ? &steps_[done_++] : nullptr;
    }

    void EditHistory::clear() {
        steps_.clear();
        done_ = 0;
        open_ = false;
    }
}
