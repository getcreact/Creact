#ifndef CREACT_BENCH_TABLE_H
#define CREACT_BENCH_TABLE_H

#include "report.h"

#include <optional>
#include <string>
#include <vector>

namespace creact::bench {
    using Cells = std::vector<std::string>;

    std::string formatGrid(const Cells &header, const std::vector<Cells> &rows);

    std::string formatMs(double ms);

    std::string formatSummary(const Summary &summary);

    std::string formatMegabytes(std::optional<int64_t> bytes);

    std::string formatReport(const Report &report);
}

#endif
