#ifndef CREACT_INPUT_ROUTER_EVENT_ROUTER_H
#define CREACT_INPUT_ROUTER_EVENT_ROUTER_H

#include "input/router/context.h"
#include "input/router/cursor.h"
#include "input/router/focus.h"
#include "input/router/gamepad.h"
#include "input/router/hover.h"
#include "input/router/keyboard.h"
#include "input/router/pointer.h"
#include "input/router/pointer_state.h"
#include "input/router/scroll_watcher.h"
#include "input/router/scrollbar_input.h"
#include "input/router/text_editing.h"
#include "input/router/wheel.h"
#include "input/router/window_tracker.h"

#include "creact/creact_event.h"

namespace creact {
    class JSRuntime;
    struct PrimitiveNode;

    struct SurfaceScale {
        float x = 1.0f;
        float y = 1.0f;
    };

    SurfaceScale logicalPerPhysical(int logicalW, int logicalH, int physicalW, int physicalH);

    struct EventRouter {
        explicit EventRouter(JSRuntime *runtime);

        RouterContext ctx;
        CursorTracker cursor;
        HoverTracker hover;
        FocusTracker focus;
        TextEditingRouter editing;
        ScrollbarInput scrollbars;
        PointerRouter pointer;
        WheelRouter wheel;
        KeyboardRouter keyboard;
        GamepadRouter gamepad;
        PointerState pointerState;
        ScrollWatcher scrollWatcher;
        WindowTracker window;

        bool route(const creact_event &ev, SurfaceScale scale);

        void forget(PrimitiveNode *node);

        void tick(float dt, float logicalW, float logicalH);

    private:
        bool routePointer(const creact_event &ev, SurfaceScale scale);

        bool routeWheel(const creact_event &ev, SurfaceScale scale);

        void releaseDetachedNodes();
    };
}

#endif
