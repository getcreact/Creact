#include <doctest/doctest.h>

#include "file_fixtures.h"

#include "engine/bindings/storage_writer.h"

#include <string>

namespace creact::test {
    TEST_CASE("storage writer: keeps only the newest snapshot and finishes it before it goes away") {
        TempDir temp("storage_writer");
        const std::string dir = (temp.path() / "store").string();
        {
            StorageWriter writer;
            for (int i = 0; i < 50; ++i) writer.submit(dir, "{\"n\":\"" + std::to_string(i) + "\"}");
        }

        CHECK(readFile(storageFilePath(dir)) == "{\"n\":\"49\"}");
    }

    TEST_CASE("storage writer: writes in the background without being destroyed") {
        TempDir temp("storage_writer_live");
        const std::string dir = temp.path().string();
        StorageWriter writer;
        writer.submit(dir, "{\"live\":\"1\"}");

        CHECK(readOnceWritten(storageFilePath(dir), "{\"live\":\"1\"}") == "{\"live\":\"1\"}");
    }
}
