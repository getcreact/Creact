#include <doctest/doctest.h>

#include "buffered_log.h"
#include "c_host_fixture.h"

#include "creact/creact.h"

#include <atomic>
#include <cstdint>
#include <thread>

namespace creact::test {
    namespace {
        struct CLogCapture {
            std::atomic<int> records{0};
            std::atomic<int> belowError{0};
        };

        void captureLog(void *user, int32_t level, const char *) {
            auto *capture = static_cast<CLogCapture *>(user);
            ++capture->records;
            if (level < CREACT_LOG_LEVEL_ERROR) ++capture->belowError;
        }

        void restoreTestLogSink() {
            creact_set_log_sink(nullptr, nullptr);
            installBufferedLogSink();
        }

        void waitForRecords(const CLogCapture &capture, int count) {
            while (capture.records < count) std::this_thread::yield();
        }
    }

    TEST_CASE("c api log: the log level drops records below it") {
        CLogCapture capture;
        creact_set_log_sink(&captureLog, &capture);
        creact_set_log_level(CREACT_LOG_LEVEL_ERROR);

        creact_host_create_info ci = brokenCHostInfo();
        creact_host_destroy(creact_host_create(&ci));

        creact_set_log_level(CREACT_LOG_LEVEL_DEBUG);
        restoreTestLogSink();

        CHECK(capture.records > 0);
        CHECK(capture.belowError == 0);
    }

    TEST_CASE("c api log: after creact_set_log_sink returns, the previous sink hears nothing more") {
        std::atomic<bool> stop{false};
        std::thread logger([&] {
            while (!stop) {
                creact_host_create_info ci = brokenCHostInfo();
                ci.struct_size = 0;
                creact_host_create(&ci);
            }
        });

        CLogCapture first;
        creact_set_log_sink(&captureLog, &first);
        waitForRecords(first, 10);

        CLogCapture second;
        creact_set_log_sink(&captureLog, &second);
        const int firstAfterSwap = first.records;
        waitForRecords(second, 10);

        stop = true;
        logger.join();
        restoreTestLogSink();

        CHECK(first.records == firstAfterSwap);
    }
}
