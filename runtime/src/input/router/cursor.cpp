#include "input/router/cursor.h"

#include "input/router/context.h"
#include "input/router/focus_order.h"

#include <optional>
#include <string_view>
#include <utility>

namespace creact {
    namespace {
        struct CursorName {
            const char *name;
            creact_cursor shape;
        };

        constexpr CursorName kCursorNames[] = {
            {"default", CREACT_CURSOR_DEFAULT},
            {"auto", CREACT_CURSOR_DEFAULT},
            {"pointer", CREACT_CURSOR_POINTER},
            {"text", CREACT_CURSOR_TEXT},
            {"crosshair", CREACT_CURSOR_CROSSHAIR},
            {"wait", CREACT_CURSOR_WAIT},
            {"progress", CREACT_CURSOR_PROGRESS},
            {"move", CREACT_CURSOR_MOVE},
            {"not-allowed", CREACT_CURSOR_NOT_ALLOWED},
            {"ns-resize", CREACT_CURSOR_NS_RESIZE},
            {"ew-resize", CREACT_CURSOR_EW_RESIZE},
            {"nesw-resize", CREACT_CURSOR_NESW_RESIZE},
            {"nwse-resize", CREACT_CURSOR_NWSE_RESIZE},
            {"n-resize", CREACT_CURSOR_N_RESIZE},
            {"e-resize", CREACT_CURSOR_E_RESIZE},
            {"s-resize", CREACT_CURSOR_S_RESIZE},
            {"w-resize", CREACT_CURSOR_W_RESIZE},
            {"ne-resize", CREACT_CURSOR_NE_RESIZE},
            {"nw-resize", CREACT_CURSOR_NW_RESIZE},
            {"se-resize", CREACT_CURSOR_SE_RESIZE},
            {"sw-resize", CREACT_CURSOR_SW_RESIZE},
            {"col-resize", CREACT_CURSOR_COL_RESIZE},
            {"row-resize", CREACT_CURSOR_ROW_RESIZE},
            {"all-scroll", CREACT_CURSOR_ALL_SCROLL},
            {"grab", CREACT_CURSOR_GRAB},
            {"grabbing", CREACT_CURSOR_GRABBING},
            {"help", CREACT_CURSOR_HELP},
            {"zoom-in", CREACT_CURSOR_ZOOM_IN},
            {"zoom-out", CREACT_CURSOR_ZOOM_OUT},
            {"none", CREACT_CURSOR_NONE},
        };

        creact_cursor cursorNamed(std::string_view name) {
            for (const CursorName &entry: kCursorNames) {
                if (name == entry.name) return entry.shape;
            }

            return CREACT_CURSOR_DEFAULT;
        }

        std::optional<creact_cursor> userAgentCursor(const PrimitiveNode *n) {
            if (n->type == PrimitiveType::TextInput) return CREACT_CURSOR_TEXT;

            if (isButtonRole(n)) return isDisabled(n) ? CREACT_CURSOR_DEFAULT : CREACT_CURSOR_POINTER;

            return std::nullopt;
        }

        creact_cursor cursorForHit(const PrimitiveNode *hit) {
            for (const PrimitiveNode *n = hit; n; n = n->parent) {
                if (!n->paint.cursor.empty()) return cursorNamed(n->paint.cursor);

                if (const std::optional<creact_cursor> fallback = userAgentCursor(n)) return *fallback;
            }

            return CREACT_CURSOR_DEFAULT;
        }
    }

    void CursorTracker::setSink(std::function<void(creact_cursor)> sink) {
        sink_ = std::move(sink);
        published_ = false;
    }

    void CursorTracker::showFor(const PrimitiveNode *hit) {
        const creact_cursor want = cursorForHit(hit);
        if (published_ && last_ == want) return;

        if (sink_) sink_(want);

        last_ = want;
        published_ = true;
        ctx_.visualDirty = true;
    }
}
