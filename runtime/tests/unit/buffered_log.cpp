#include "buffered_log.h"

#include <doctest/doctest.h>

#include "diagnostics/log.h"

#include <iostream>
#include <mutex>
#include <string>

namespace creact::test {
    namespace {
        std::mutex g_bufferMutex;
        std::string g_buffer;

        const char *tagFor(creact::diag::LogLevel level) {
            switch (level) {
                case creact::diag::LogLevel::Debug: return "debug";
                case creact::diag::LogLevel::Info: return "info";
                case creact::diag::LogLevel::Warn: return "warn";
                case creact::diag::LogLevel::Error: return "error";
            }

            return "info";
        }

        void append(creact::diag::LogLevel level, const char *message) {
            std::lock_guard<std::mutex> lock(g_bufferMutex);
            g_buffer += "[creact:";
            g_buffer += tagFor(level);
            g_buffer += "] ";
            g_buffer += message;
            g_buffer += '\n';
        }

        std::string takeBuffer() {
            std::lock_guard<std::mutex> lock(g_bufferMutex);
            std::string out;
            out.swap(g_buffer);

            return out;
        }

        struct BufferedLogListener : doctest::IReporter {
            explicit BufferedLogListener(const doctest::ContextOptions &) {}

            void report_query(const doctest::QueryData &) override {}

            void test_run_start() override { installBufferedLogSink(); }

            void test_run_end(const doctest::TestRunStats &) override {}

            void test_case_start(const doctest::TestCaseData &) override { takeBuffer(); }

            void test_case_reenter(const doctest::TestCaseData &) override {}

            void test_case_end(const doctest::CurrentTestCaseStats &stats) override {
                const std::string logs = takeBuffer();
                if (stats.testCaseSuccess || logs.empty()) return;

                std::cout << "captured creact logs:\n" << logs << std::flush;
            }

            void test_case_exception(const doctest::TestCaseException &) override {}

            void subcase_start(const doctest::SubcaseSignature &) override {}

            void subcase_end() override {}

            void log_assert(const doctest::AssertData &) override {}

            void log_message(const doctest::MessageData &) override {}

            void test_case_skipped(const doctest::TestCaseData &) override {}
        };

        REGISTER_LISTENER("creact-buffered-log", 1, BufferedLogListener);
    }

    void installBufferedLogSink() {
        creact::diag::setLogSink(&append);
    }
}
