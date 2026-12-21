#ifndef CREACT_TESTS_UNIT_SKIPPED_CASES_H
#define CREACT_TESTS_UNIT_SKIPPED_CASES_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace creact::test {
    enum class Missing { Gl, SystemFont, Locale, Svg, Other };

    const char *missingName(Missing what);

    const char *requireVariable(Missing what);

    struct SkippedCase {
        Missing what;
        std::string test;
        std::string reason;
    };

    class SkippedCases {
    public:
        void add(Missing what, const std::string &test, const std::string &reason);

        size_t count() const { return cases_.size(); }

        std::map<std::string, size_t> countByKind() const;

        bool exceeds(const char *limit) const;

        std::string summary() const;

    private:
        std::vector<SkippedCase> cases_;
    };

    bool isRequired(Missing what);

    std::string requiredSkipFailure(Missing what, const std::string &reason);

    void skipCase(Missing what, const std::string &reason);

    int finishSkippedCases(int doctestResult);
}

#define CREACT_SKIP_CASE(what, reason) \
    do { \
        test::skipCase(test::Missing::what, reason); \
        return; \
    } while (false)

#endif
