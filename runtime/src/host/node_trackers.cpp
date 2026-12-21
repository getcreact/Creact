#include "host/node_trackers.h"

namespace creact {
    void NodeTrackers::track(PrimitiveNode *node) {
        if (node->type == PrimitiveType::Svg) svgRasters_.track(node);
        if (drawsImageAsset(node->type)) gifs_.track(node);
        if (node->type == PrimitiveType::Image) imageLoads_.track(node);
        if (node->type == PrimitiveType::TextInput) caretBlink_.track(node);
    }

    void NodeTrackers::forget(PrimitiveNode *node) {
        if (node->type == PrimitiveType::Svg) svgRasters_.forget(node);
        if (drawsImageAsset(node->type)) gifs_.forget(node);
        if (node->type == PrimitiveType::Image) imageLoads_.forget(node);
        if (node->type == PrimitiveType::TextInput) caretBlink_.forget(node);
    }
}
