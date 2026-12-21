#ifndef CREACT_TESTS_UNIT_ENGINE_TEST_SUPPORT_H
#define CREACT_TESTS_UNIT_ENGINE_TEST_SUPPORT_H

#include <doctest/doctest.h>

#include "buffered_log.h"
#include "diagnostics/log.h"
#include "engine/js_runtime.h"
#include "null_driver.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace creact::test {
    class RecordingDriver : public NullDriver {
    public:
        std::vector<std::string> calls;
        uint32_t nextHandle = 1;
        bool throwOnAppend = false;

        uint32_t createPrimitive(const char *type, const char *, size_t) override {
            calls.push_back(std::string("create ") + type);

            return nextHandle++;
        }

        void destroyPrimitive(uint32_t h) override { record("destroy", h); }

        void setProps(uint32_t h, const char *, size_t) override { record("setProps", h); }

        void setPropsDecoded(uint32_t h, const creact::PropMap &, const std::vector<std::string> *) override {
            record("setPropsDecoded", h);
        }

        void appendChild(uint32_t p, uint32_t c) override {
            if (throwOnAppend) throw std::runtime_error("driver refused appendChild");

            record("append", p, c);
        }

        void removeChild(uint32_t p, uint32_t c) override { record("remove", p, c); }

        void insertBefore(uint32_t p, uint32_t c, uint32_t b) override { record("insert", p, c, b); }

        void setRoot(uint32_t h) override { record("setRoot", h); }

    private:
        void record(const char *op, uint32_t a, uint32_t b = 0, uint32_t c = 0) {
            std::string line = std::string(op) + " " + std::to_string(a);
            if (b) line += " " + std::to_string(b);

            if (c) line += " " + std::to_string(c);

            calls.push_back(std::move(line));
        }
    };

    class LogCapture {
    public:
        LogCapture() {
            lines().clear();
            creact::diag::setLogSink(&record);
        }

        ~LogCapture() { installBufferedLogSink(); }

        LogCapture(const LogCapture &) = delete;

        LogCapture &operator=(const LogCapture &) = delete;

        bool contains(std::string_view needle) const {
            for (const auto &line: lines()) {
                if (line.find(needle) != std::string::npos) return true;
            }

            return false;
        }

        size_t count(std::string_view needle) const {
            size_t n = 0;
            for (const auto &line: lines()) {
                if (line.find(needle) != std::string::npos) ++n;
            }

            return n;
        }

        std::string all() const {
            std::string out;
            for (const auto &line: lines()) out += line + "\n";

            return out;
        }

    private:
        static std::vector<std::string> &lines() {
            static std::vector<std::string> captured;

            return captured;
        }

        static void record(creact::diag::LogLevel, const char *msg) { lines().emplace_back(msg); }
    };

    struct EngineFixture {
        RecordingDriver driver;
        creact::JSRuntime rt;

        EngineFixture() : rt(options(&driver)) {
            std::string err;
            REQUIRE_MESSAGE(rt.init(&err), err);
        }

        static creact::JSRuntime::Options options(RecordingDriver *d) {
            creact::JSRuntime::Options o;
            o.driver = d;

            return o;
        }

        bool eval(const std::string &source, std::string *error = nullptr) {
            std::string ignored;

            return rt.evalBundle(source, "<test>", error ? error : &ignored);
        }

        bool holds(const std::string &expression) {
            return eval("if (!(" + expression + ")) throw new Error('expected: ' + " + quoted(expression) + ");");
        }

        static std::string quoted(const std::string &s) {
            std::string out = "'";
            for (char c: s) {
                if (c == '\'' || c == '\\') out.push_back('\\');

                out.push_back(c);
            }

            return out + "'";
        }
    };
}

#endif
