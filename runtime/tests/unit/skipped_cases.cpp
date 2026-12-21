#include "skipped_cases.h"

#include <doctest/doctest.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>

namespace creact::test {
    namespace {
        SkippedCases &runSkippedCases() {
            static SkippedCases cases;

            return cases;
        }

        std::string currentTestName() {
            const doctest::ContextOptions *options = doctest::getContextOptions();
            if (!options || !options->currentTest) return "(outside a test case)";

            return options->currentTest->m_name;
        }

        bool isSet(const char *variable) {
            const char *value = std::getenv(variable);

            return value && *value && std::string(value) != "0";
        }

        void writeReport(const std::string &text) {
            const char *path = std::getenv("CREACT_SKIP_REPORT");
            if (!path || !*path) return;

            std::ofstream(path, std::ios::binary | std::ios::trunc) << text;
        }
    }

    const char *missingName(Missing what) {
        switch (what) {
            case Missing::Gl: return "gl";
            case Missing::SystemFont: return "system-font";
            case Missing::Locale: return "locale";
            case Missing::Svg: return "svg";
            case Missing::Other: return "other";
        }

        return "other";
    }

    const char *requireVariable(Missing what) {
        switch (what) {
            case Missing::Gl: return "CREACT_REQUIRE_GL";
            case Missing::SystemFont: return "CREACT_REQUIRE_SYSTEM_FONT";
            case Missing::Locale: return "CREACT_REQUIRE_LOCALE";
            case Missing::Svg: return "CREACT_REQUIRE_SVG";
            case Missing::Other: return "CREACT_REQUIRE_OTHER";
        }

        return "CREACT_REQUIRE_OTHER";
    }

    void SkippedCases::add(Missing what, const std::string &test, const std::string &reason) {
        for (const SkippedCase &known: cases_) {
            if (known.test == test) return;
        }
        cases_.push_back({what, test, reason});
    }

    std::map<std::string, size_t> SkippedCases::countByKind() const {
        std::map<std::string, size_t> counts;
        for (const SkippedCase &skipped: cases_) ++counts[missingName(skipped.what)];

        return counts;
    }

    bool SkippedCases::exceeds(const char *limit) const {
        if (!limit || !*limit) return false;

        char *end = nullptr;
        const unsigned long allowed = std::strtoul(limit, &end, 10);
        if (end == limit || *end != '\0') return true;

        return cases_.size() > allowed;
    }

    std::string SkippedCases::summary() const {
        std::string text = "[creact_unit] " + std::to_string(cases_.size()) + " test case(s) skipped at run time";
        for (const auto &[kind, count]: countByKind()) text += ", " + kind + ": " + std::to_string(count);
        text += "\n";
        for (const SkippedCase &skipped: cases_) {
            text += "[creact_unit]   skipped (" + std::string(missingName(skipped.what)) + ") " + skipped.test + ": " +
                    skipped.reason + "\n";
        }

        return text;
    }

    bool isRequired(Missing what) {
        return isSet(requireVariable(what));
    }

    std::string requiredSkipFailure(Missing what, const std::string &reason) {
        return reason + " (" + requireVariable(what) + " is set, so this is a failure)";
    }

    void skipCase(Missing what, const std::string &reason) {
        if (isRequired(what)) {
            FAIL_CHECK(requiredSkipFailure(what, reason));

            return;
        }
        MESSAGE("skipped: " << reason);
        runSkippedCases().add(what, currentTestName(), reason);
    }

    int finishSkippedCases(int doctestResult) {
        const SkippedCases &cases = runSkippedCases();
        const std::string summary = cases.summary();
        writeReport(summary);
        if (cases.count() == 0) return doctestResult;

        std::fputs(summary.c_str(), stderr);
        const char *limit = std::getenv("CREACT_MAX_SKIPPED");
        if (!cases.exceeds(limit)) return doctestResult;

        std::fprintf(stderr, "[creact_unit] more test cases skipped than CREACT_MAX_SKIPPED=%s allows\n", limit);

        return doctestResult != 0 ? doctestResult : 1;
    }
}
