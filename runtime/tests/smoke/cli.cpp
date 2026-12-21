#include "cli.h"

#include <cstring>

namespace creact::smoke {
    namespace {
        void removeArgs(int &argc, char **argv, int index, int count) {
            for (int j = index; j + count < argc; ++j) argv[j] = argv[j + count];
            argc -= count;
            for (int k = 0; k < count; ++k) argv[argc + k] = nullptr;
        }
    }

    bool takeFlag(int &argc, char **argv, const char *flag) {
        for (int i = 1; i < argc; ++i) {
            if (std::strcmp(argv[i], flag) != 0) continue;

            removeArgs(argc, argv, i, 1);

            return true;
        }

        return false;
    }

    bool takeFlagValue(int &argc, char **argv, const char *flag, std::string &value) {
        const size_t flagLen = std::strlen(flag);
        for (int i = 1; i < argc; ++i) {
            if (std::strncmp(argv[i], flag, flagLen) == 0 && argv[i][flagLen] == '=') {
                value = argv[i] + flagLen + 1;
                removeArgs(argc, argv, i, 1);

                return true;
            }

            if (std::strcmp(argv[i], flag) != 0) continue;

            if (i + 1 >= argc) {
                value.clear();
                removeArgs(argc, argv, i, 1);

                return true;
            }

            value = argv[i + 1];
            removeArgs(argc, argv, i, 2);

            return true;
        }

        return false;
    }
}
