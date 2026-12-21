#ifndef CREACT_SMOKE_CLI_H
#define CREACT_SMOKE_CLI_H

#include <string>

namespace creact::smoke {
    inline constexpr int kSkipExitCode = CREACT_SMOKE_SKIP_EXIT_CODE;

    bool takeFlag(int &argc, char **argv, const char *flag);

    bool takeFlagValue(int &argc, char **argv, const char *flag, std::string &value);
}

#endif
