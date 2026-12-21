#ifndef CREACT_TESTS_UNIT_OP_LOG_H
#define CREACT_TESTS_UNIT_OP_LOG_H

#include "mini_driver.h"

#include <cstdint>
#include <string>
#include <vector>

namespace creact::test {
    struct LogOp {
        char kind = 0;
        uint32_t a = 0, b = 0, c = 0;
        std::string type;
        std::string json;
    };

    inline std::vector<std::string> splitTabs(const std::string &line) {
        std::vector<std::string> fields;
        size_t start = 0;
        while (true) {
            const size_t tab = line.find('\t', start);
            if (tab == std::string::npos) {
                fields.push_back(line.substr(start));

                return fields;
            }

            fields.push_back(line.substr(start, tab - start));
            start = tab + 1;
        }
    }

    inline uint32_t field(const std::vector<std::string> &f, size_t i) {
        return uint32_t(std::stoul(f[i]));
    }

    inline bool parseOp(const std::vector<std::string> &f, LogOp *op) {
        op->kind = f[0][0];
        switch (op->kind) {
            case 'C':
                op->a = field(f, 1);
                op->type = f[2];

                return true;
            case 'P':
                op->a = field(f, 1);
                op->json = f.size() > 2 ? f[2] : "";

                return true;
            case 'A':
            case 'R':
                op->a = field(f, 1);
                op->b = field(f, 2);

                return true;
            case 'I':
                op->a = field(f, 1);
                op->b = field(f, 2);
                op->c = field(f, 3);

                return true;
            case 'D':
            case 'T': op->a = field(f, 1); return true;
            default: return false;
        }
    }

    inline std::vector<LogOp> parseOpLog(const std::string &text) {
        std::vector<LogOp> ops;
        size_t i = 0;
        while (i < text.size()) {
            size_t eol = text.find('\n', i);
            if (eol == std::string::npos) eol = text.size();

            std::string line = text.substr(i, eol - i);
            i = eol + 1;
            if (!line.empty() && line.back() == '\r') line.pop_back();

            if (line.empty()) continue;

            LogOp op;
            if (parseOp(splitTabs(line), &op)) ops.push_back(std::move(op));
        }

        return ops;
    }

    inline void replayOps(MiniDriver &driver, const std::vector<LogOp> &ops) {
        for (const auto &op: ops) {
            switch (op.kind) {
                case 'C': driver.createAt(op.a, op.type.c_str()); break;
                case 'P': driver.setProps(op.a, op.json.c_str(), op.json.size()); break;
                case 'A': driver.appendChild(op.a, op.b); break;
                case 'R': driver.removeChild(op.a, op.b); break;
                case 'I': driver.insertBefore(op.a, op.b, op.c); break;
                case 'D': driver.destroyPrimitive(op.a); break;
                case 'T': driver.setRoot(op.a); break;
                default: break;
            }
        }
    }

    inline void createLoggedNodes(MiniDriver &driver, const std::vector<LogOp> &ops) {
        for (const auto &op: ops) {
            if (op.kind == 'C') driver.createAt(op.a, op.type.c_str());
        }
    }
}

#endif
