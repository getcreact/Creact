#ifndef CREACT_TESTS_UNIT_SCOPED_NUMERIC_LOCALE_H
#define CREACT_TESTS_UNIT_SCOPED_NUMERIC_LOCALE_H

#include <clocale>
#include <string>

namespace creact::test {
    class ScopedNumericLocale {
    public:
        ScopedNumericLocale() {
            const char *current = std::setlocale(LC_NUMERIC, nullptr);
            previous_ = current ? current : "C";
            for (const char *name:
                 {"de-DE", "fr-FR", "French_France.1252", "de_DE.UTF-8", "fr_FR.UTF-8", "German", "French"}) {
                if (std::setlocale(LC_NUMERIC, name)) {
                    active_ = true;
                    break;
                }
            }
        }

        ~ScopedNumericLocale() { std::setlocale(LC_NUMERIC, previous_.c_str()); }

        ScopedNumericLocale(const ScopedNumericLocale &) = delete;

        ScopedNumericLocale &operator=(const ScopedNumericLocale &) = delete;

        bool active() const { return active_; }

    private:
        std::string previous_;
        bool active_ = false;
    };
}

#endif
