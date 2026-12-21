#include <doctest/doctest.h>

#include "allocation_counter.h"
#include "scoped_numeric_locale.h"
#include "skipped_cases.h"

#include "input/router/event_json.h"

#include <cstddef>
#include <string>
#include <utility>

namespace creact::test {
    namespace {
        template<class Build>
        std::size_t heapBytesWhile(Build build) {
            const std::size_t before = bytesAllocatedOnThisThread();
            const PathJson json = build();

            return bytesAllocatedOnThisThread() - before;
        }
    }

    TEST_CASE("event json: pointer json keeps a dot decimal point under a comma locale") {
        ScopedNumericLocale commaDecimals;
        if (!commaDecimals.active()) CREACT_SKIP_CASE(Locale, "no comma-decimal locale installed");

        const PointerJson pointer{"pointermove", 1.5f, 2.25f, 0.5f, 0.75f, 10.5f, 20.0f, 0};
        const std::string json = pointerEventJson(pointer);

        CHECK(json.find("\"x\":1.50") != std::string::npos);
        CHECK(json.find("\"localY\":0.75") != std::string::npos);
    }

    TEST_CASE("event json: values without a text payload are built without a heap allocation") {
        PointerFields fields;
        fields.x = 4.0f;
        fields.y = 8.0f;

        CHECK(heapBytesWhile([&] { return pointerJson("pointerMove", fields); }) == 0);
        CHECK(heapBytesWhile([&] { return wheelJson(fields, 0.0f, 120.0f, WheelDeltaMode::Pixel); }) == 0);
        CHECK(heapBytesWhile([] { return focusJson("focus", text_edit::FocusCause::Pointer, nullptr, false); }) == 0);
        CHECK(heapBytesWhile([] { return scrollJson(0.0f, 40.0f); }) == 0);
        CHECK(heapBytesWhile([] { return selectJson(1, 3); }) == 0);
    }

    TEST_CASE("event json: values move their text payload in, so a long text costs no more heap than an empty one") {
        std::string emptyText;
        std::string longText = "typed text that is longer than any small string buffer";
        std::string emptyValue;
        std::string longValue = "field value that is longer than any small string buffer";

        const std::size_t emptyTextBytes = heapBytesWhile(
            [&] { return textJson("beforeInput", std::move(emptyText)); });
        const std::size_t longTextBytes = heapBytesWhile([&] { return textJson("beforeInput", std::move(longText)); });
        const std::size_t emptyValueBytes = heapBytesWhile([&] { return changeJson(std::move(emptyValue), 0, 0); });
        const std::size_t longValueBytes = heapBytesWhile([&] { return changeJson(std::move(longValue), 2, 2); });

        CHECK(longTextBytes == emptyTextBytes);
        CHECK(longValueBytes == emptyValueBytes);
    }

    TEST_CASE("event json: the path handles are rendered after the event fields") {
        PrimitiveNode leaf;
        leaf.handle = 7;
        PrimitiveNode root;
        root.handle = 1;

        const std::string json = selectJson(1, 3).render(NodePath{&leaf, &root});

        CHECK(json == R"({"type":"select","selectionStart":1,"selectionEnd":3,"path":[7,1]})");
    }
}
