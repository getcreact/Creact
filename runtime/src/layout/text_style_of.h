#ifndef CREACT_LAYOUT_TEXT_STYLE_OF_H
#define CREACT_LAYOUT_TEXT_STYLE_OF_H

#include "render/primitive_node.h"
#include "render/text_layout_cache.h"

namespace creact {
    TextStyle textStyleOf(const PrimitiveNode::Paint &p);

    TextStyle textStyleOfRun(TextRunStyle run, WhiteSpaceMode whiteSpace);
}

#endif
