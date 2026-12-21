#ifndef CREACT_TEXT_EDIT_EDIT_HISTORY_H
#define CREACT_TEXT_EDIT_EDIT_HISTORY_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace creact::text_edit {
    enum class EditKind : uint8_t { Typing, DeleteBackward, DeleteForward, Discrete };

    struct EditStep {
        size_t at = 0;
        std::string removed;
        std::string inserted;
        size_t anchorBefore = 0;
        size_t focusBefore = 0;
        size_t anchorAfter = 0;
        size_t focusAfter = 0;
    };

    class EditHistory {
    public:
        void record(EditKind kind, EditStep step, double nowMs);

        const EditStep *undo();

        const EditStep *redo();

        void seal() { open_ = false; }

        void clear();

        bool empty() const { return steps_.empty(); }

    private:
        bool isOpenFor(EditKind kind, double nowMs) const;

        bool merge(EditKind kind, const EditStep &step);

        void append(EditStep step);

        std::vector<EditStep> steps_;
        size_t done_ = 0;
        double lastMs_ = 0.0;
        EditKind lastKind_ = EditKind::Discrete;
        bool open_ = false;
    };
}

#endif
