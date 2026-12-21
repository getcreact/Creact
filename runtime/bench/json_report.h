#ifndef CREACT_BENCH_JSON_REPORT_H
#define CREACT_BENCH_JSON_REPORT_H

#include "report.h"

#include <string>

namespace creact::bench {
    std::string toJson(const Report &report);
}

#endif
