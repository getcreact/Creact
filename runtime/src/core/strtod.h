#ifndef CREACT_CORE_STRTOD_H
#define CREACT_CORE_STRTOD_H

namespace creact {
    double parseDecimal(const char *p, char **endp);

    const char *numberSpanEnd(const char *begin, const char *end, bool allowPlusSign);
}

#endif
