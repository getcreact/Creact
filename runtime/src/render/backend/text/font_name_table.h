#ifndef CREACT_RENDER_BACKEND_TEXT_FONT_NAME_TABLE_H
#define CREACT_RENDER_BACKEND_TEXT_FONT_NAME_TABLE_H

#include "render/backend/text/font_table_view.h"
#include "render/backend/text/font_tables.h"

namespace creact {
    void parseNameTable(const FontTableView &table, FontTableInfo &out);
}

#endif
