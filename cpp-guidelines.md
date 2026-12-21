# C++ guidelines

These rules cover the C++ runtime (`runtime/src`, `runtime/include`, `runtime/tests`, `runtime/bench`) and its CMake. The code is C++20. Layout is whatever `.clang-format` produces, so run it and don't format by hand.

## Files

1. **One purpose per file.** Keep files under about 200 lines. When a file grows past that, split it by concern.

2. **File names are snake_case and say what the file does.** A `.cpp` and its `.h` share a name. `.hpp` is only for the public C++ headers in `runtime/include/creact`.

   ```
   Good: text_edit/edit_history.h, layout/scroll_anchor.cpp
   Bad:  layout/helpers.h, render/utils.cpp, text_editor_new.cpp, json_v2.h
   ```

3. **Shared types get their own header.** When several files use a struct or enum, put it in a header that holds only types (like `text_edit/field_props.h`), not in the header of whichever function used it first.

## Naming

1. **Types, enums and enumerators are PascalCase.** Functions, variables and struct fields are camelCase. Private members end in `_`. Named constants start with `k`. Macros are `CREACT_UPPER_CASE`. Namespaces are lowercase.

   ```cpp
   // Good
   enum class EditKind : uint8_t { Typing, DeleteBackward, Discrete };
   constexpr double kMergeWindowMs = 1000.0;

   class EditHistory {
   public:
       void record(EditKind kind, EditStep step, double nowMs);

   private:
       std::vector<EditStep> steps_;
   };

   // Bad
   enum edit_kind { EDIT_TYPING, EDIT_DELETE };
   const double MERGE_WINDOW = 1000.0;
   JSValue js_dispatch(JSContext *ctx, ...);
   ```

2. **Split enums by meaning.** One enum per concept. Don't put unrelated values in one enum because they live in the same struct.

3. **Names describe what a thing is now.** No history or narration in names: no `New`, `Old`, `Legacy`, `Fixed`, `Actually`, `Temp`, `Helper`, `Util`, `V2`, `doTheWork`.

   ```cpp
   // Good
   bool isFixedContainingBlock(const PrimitiveNode *node);

   // Bad
   bool isFixedContainingBlockNew(const PrimitiveNode *node);
   bool helperCheckNode(const PrimitiveNode *node);
   ```

## Functions

1. **Small functions with names that read at the call site.** One job per function. If you want a comment to explain a block, move the block into a function whose name says it.

   ```cpp
   // Good
   if (!isOpenFor(kind, nowMs)) append(std::move(step));

   // Bad
   if (kind != lastKind_ || nowMs - lastMs_ > 1000.0 || !open_) {
       steps_.resize(done_);
       steps_.push_back(std::move(step));
       ++done_;
   }
   ```

2. **Pass values in. Don't reach for globals.** A function gets what it needs as arguments or from its object. Mutable namespace-scope state is only for things that really are process-wide, like the log sink.

   ```cpp
   // Good
   StickyOffset stickyOffsetOf(const PrimitiveNode *node, const LayoutFeatures &features);

   // Bad
   namespace { std::atomic<bool> gFixedSeen{false}; }
   bool fixedPositionSeen() { return gFixedSeen.load(); }
   ```

3. **Keep logic apart from wiring.** QuickJS bindings, C adapters and SDL glue convert arguments and forward the call. The logic lives in plain functions that a test can call without a window, a GPU or a JS runtime.

   ```cpp
   // Good
   JSValue jsScroll(JSContext *ctx, JSValueConst, int argc, JSValueConst *argv) {
       const auto request = scrollRequestFrom(ctx, argc, argv);
       if (request) driverOf(ctx).scrollTo(*request);

       return JS_UNDEFINED;
   }

   // Bad: clamping, scroll anchoring and event dispatch written inline in the binding.
   ```

4. **File-local functions go in an anonymous namespace,** not `static`.

## Types and values

1. **Use `enum class`.** For bit flags, use an `enum class` with the operators it needs, not a plain enum with prefixed names.

   ```cpp
   // Good
   enum class TouchAction : uint8_t { PanX = 1u << 0, PanY = 1u << 1, PinchZoom = 1u << 2 };

   // Bad
   enum TouchActionBit : uint8_t { kTouchPanX = 1u << 0, kTouchPanY = 1u << 1 };
   enum TextAlign : uint8_t { TA_Start, TA_Center, TA_End };
   ```

2. **Const by default.** Locals that don't change are `const`. Member functions that don't change the object are `const`. Take `const T &` or `const T *` unless you modify the argument.

3. **Views at boundaries.** Take `std::string_view` for text and `std::span<const T>` for arrays you only read. Store `std::string` and `std::vector` when you keep the data.

   ```cpp
   // Good
   std::optional<JsonNode> parseJsonTree(std::string_view json, std::string *error);
   void uploadRows(std::span<const uint8_t> pixels);

   // Bad
   std::optional<JsonNode> parseJsonTree(const std::string &json, std::string *error);
   void uploadRows(const uint8_t *pixels, size_t len);
   ```

4. **`std::optional` for "maybe a value".** Not a sentinel like `-1` or an empty string, and not a bool plus an out parameter when the value is the whole result.

5. **Casts.** Use a functional cast for plain number conversions (`float(width)`), `static_cast` for everything else, and `reinterpret_cast` only at C, GPU or file format boundaries. Never C-style casts.

## Ownership

1. **No raw `new` or `delete`.** Owners are `std::unique_ptr` (made with `std::make_unique`), containers or values. C library objects get a `unique_ptr` with their free function as the deleter.

   ```cpp
   // Good
   std::unique_ptr<YGConfig, decltype(&YGConfigFree)> yogaConfig{YGConfigNew(), &YGConfigFree};
   auto node = std::make_unique<PrimitiveNode>();

   // Bad
   Layout::Layout() : impl_(new Impl) {}
   Layout::~Layout() { delete impl_; }
   ```

2. **A raw pointer or reference never owns.** If it can be null, take a pointer. If it can't, take a reference.

3. **The one exception is the C boundary.** A `creact_host *` returned by `creact_host_create` and a token handed through a C callback are created with `new` and destroyed with `delete`. Keep the `new` and the matching `delete` in the same file.

4. **Rule of zero.** Let members clean themselves up. A class that owns something it can't copy deletes its copy operations.

## Errors

1. **Expected failures are return values.** Return `bool` or `std::optional`, and pass error text out through a trailing `std::string *error` that may be null.

   ```cpp
   // Good
   bool evalBundle(std::string_view source, const char *filename, std::string *error = nullptr);

   // Bad
   bool evalBundle(std::string_view source, const char *filename);  // logs and swallows the reason
   void evalBundle(std::string_view source, const char *filename);  // throws on a script error
   ```

2. **Exceptions never cross the C API.** Every `extern "C"` entry point runs its body through `guarded`. Don't throw for control flow. Prefer the `std::error_code` overloads of `std::filesystem`.

3. **Nothing fails silently.** Report through `diagnostics/log.h`. No `printf`, `std::cout` or `std::cerr` in `runtime/src`.

## Headers

1. **Include guards, not `#pragma once`.** The guard is `CREACT_` plus the path: `text_edit/edit_history.h` becomes `CREACT_TEXT_EDIT_EDIT_HISTORY_H`.

2. **Include what you use, nothing more.** Forward-declare a type when the header only names it through a pointer or reference.

   ```cpp
   // Good
   namespace creact {
       struct PrimitiveNode;

       StickyOffset stickyOffsetOf(const PrimitiveNode *node);
   }

   // Bad
   #include "render/primitive_node.h"
   ```

3. **Include order.** The file's own header first, then project headers by their path from `src`, then third-party headers, then the standard library. A blank line between groups.

   ```cpp
   #include "layout/layout.h"

   #include "layout/sticky.h"
   #include "render/style/animator.h"

   #include <yoga/Yoga.h>

   #include <vector>
   ```

4. **No `using namespace` at file scope in a header.** It's fine in a `.cpp` and inside a function.

5. **Everything lives in `namespace creact`.** A nested namespace (`creact::text_edit`) is fine when a folder has its own vocabulary. Bench code is in `creact::bench` and smoke tests in `creact::smoke`.

## The public C API

1. **`runtime/include/creact/*.h` is C.** It compiles as C (the `c_header_sizes.c` test checks this) and stays stable. No C++ types, no default arguments, no overloads. The C++ wrappers live in the `.hpp` files next to it.

2. **C naming.** Functions and types are `creact_snake_case`. Enumerators are `CREACT_UPPER_CASE` with explicit values.

3. **Versioned structs grow at the end.** A struct passed in from the host starts with `uint32_t struct_size`. Add fields only at the end. Never reorder, remove or retype one.

   ```c
   // Good
   typedef struct creact_asset_source {
       uint32_t struct_size;
       void *user;
       creact_asset_read_fn read;
       creact_asset_exists_fn exists;
       creact_asset_list_fn list;
       creact_asset_free_fn free_buffer;
   } creact_asset_source;

   // Bad: a new field in the middle shifts every field after it.
   ```

## No comments, no leftovers

1. **No comments in code.** A good name replaces the comment. This holds for the public headers too.

2. **No leftovers.** No `TODO`, `FIXME` or `HACK`, no commented-out code, no `#if 0`, no debug prints, no unused parameters kept "for later".

## Tests

1. **doctest, one unit per file.** Unit tests live in `runtime/tests/unit/test_<unit>.cpp`. Shared setup goes in `<topic>_fixture.h` or `<topic>_fixtures.h`, and event and data builders in `<topic>_builders.h`.

2. **Test names are "unit: behavior" in plain words.**

   ```cpp
   // Good
   TEST_CASE("edit history: a pause longer than a second starts a new step") {

   // Bad
   TEST_CASE("bench options store the value of every flag") {
   TEST_CASE("test_merge_2") {
   ```

3. **Test the logic, not the wiring.** Call the plain function with plain values. Reach for a window, GPU device or JS runtime only when that wiring is what the test is about.

## CMake

1. **Naming.** Public functions are `creact_snake_case`, private ones `_creact_snake_case`. Local variables start with `_`. Options and cache variables are `CREACT_UPPER_CASE`.

2. **Each module in `cmake/` or `runtime/cmake/` starts with `include_guard(GLOBAL)`.**

3. **List C++ sources by name.** No `file(GLOB)` for sources, so adding a file is a visible change.

4. **No comments here either.** Name the function after what it does.
