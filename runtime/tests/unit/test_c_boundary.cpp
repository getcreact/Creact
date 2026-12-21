#include <doctest/doctest.h>

#include "host/c_boundary.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace creact::test {
    namespace {
        struct VersionedStruct {
            uint32_t struct_size = sizeof(VersionedStruct);
            int32_t value = 0;
            int32_t addedLater = 0;
        };

        constexpr size_t firstReleasedSize(const VersionedStruct &) {
            return offsetof(VersionedStruct, addedLater);
        }

        struct GrownStruct {
            VersionedStruct known;
            int32_t newerField = 0;
        };

        struct CopyResult {
            bool ok = false;
            VersionedStruct out;
            std::string error;
        };

        CopyResult copyFrom(const VersionedStruct *in) {
            CopyResult result;
            result.out.value = -1;
            const std::optional<VersionedStruct> copied = creact::copyVersionedStruct(in, "versioned_struct",
                                                                                      &result.error);
            result.ok = copied.has_value();
            if (copied) result.out = *copied;

            return result;
        }

        GrownStruct grownStruct(int32_t newerField) {
            GrownStruct grown;
            grown.known.struct_size = sizeof(GrownStruct);
            grown.known.value = 7;
            grown.newerField = newerField;

            return grown;
        }
    }

    TEST_CASE("c boundary: orEmpty turns a null C string into an empty string") {
        CHECK(creact::orEmpty(nullptr).empty());
        CHECK(creact::orEmpty("text") == "text");
    }

    TEST_CASE("c boundary: a struct of exactly the known size is copied") {
        VersionedStruct in;
        in.value = 42;

        const CopyResult result = copyFrom(&in);

        CHECK(result.ok);
        CHECK(result.out.value == 42);
        CHECK(result.error.empty());
    }

    TEST_CASE("c boundary: a struct_size below the first released layout is rejected") {
        VersionedStruct in;
        in.struct_size = firstReleasedSize(in) - 4;

        const CopyResult result = copyFrom(&in);

        CHECK_FALSE(result.ok);
        CHECK(result.out.value == -1);
        CHECK(result.error.find("smaller than the oldest versioned_struct layout") != std::string::npos);
    }

    TEST_CASE("c boundary: a grown struct whose unknown fields are zero is accepted") {
        const GrownStruct grown = grownStruct(0);

        const CopyResult result = copyFrom(&grown.known);

        CHECK(result.ok);
        CHECK(result.out.value == 7);
    }

    TEST_CASE("c boundary: a grown struct that sets unknown fields is rejected") {
        const GrownStruct grown = grownStruct(1);

        const CopyResult result = copyFrom(&grown.known);

        CHECK_FALSE(result.ok);
        CHECK(result.error.find("newer headers") != std::string::npos);
    }

    TEST_CASE("c boundary: an uninitialised struct_size is rejected without reading past the struct") {
        VersionedStruct in;
        in.struct_size = 0xCDCDCDCDu;

        const CopyResult result = copyFrom(&in);

        CHECK_FALSE(result.ok);
        CHECK(result.out.value == -1);
        CHECK(result.error.find("looks uninitialised") != std::string::npos);
    }

    TEST_CASE("c boundary: an older layout is accepted and the fields it lacks are zero-filled") {
        VersionedStruct in;
        in.struct_size = firstReleasedSize(in);
        in.value = 5;
        in.addedLater = 99;

        const CopyResult result = copyFrom(&in);

        CHECK(result.ok);
        CHECK(result.out.value == 5);
        CHECK(result.out.addedLater == 0);
    }

    TEST_CASE("c boundary: writing back fills only the fields an older caller knows") {
        VersionedStruct full;
        full.value = 3;
        full.addedLater = 4;
        VersionedStruct out;
        out.struct_size = firstReleasedSize(out);
        out.addedLater = -1;

        CHECK(creact::writeVersionedStruct(full, &out));
        CHECK(out.struct_size == firstReleasedSize(out));
        CHECK(out.value == 3);
        CHECK(out.addedLater == -1);

        VersionedStruct tooOld;
        tooOld.struct_size = 4;
        CHECK_FALSE(creact::writeVersionedStruct(full, &tooOld));
    }
}
