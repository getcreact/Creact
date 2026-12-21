#ifndef CREACT_TESTS_UNIT_HOST_SCROLLER_FIXTURE_H
#define CREACT_TESTS_UNIT_HOST_SCROLLER_FIXTURE_H

#include "module_fixture.h"

#include "host/host_tree.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace creact::test {
    struct HostScroller {
        creact::HostTree tree;
        uint32_t handle = 0;
        creact::PrimitiveNode *node = nullptr;

        explicit HostScroller(std::string_view overflow = R"("overflow":"scroll")") {
            installBrowserLayout(tree.layout());
            tree.createRoot();
            handle = create(R"({"width":200,"height":100,)" + std::string(overflow) + "}");
            tree.appendChild(handle, create(R"({"width":1000,"height":2000,"flexShrink":0})"));
            tree.setRoot(handle);
            settle();
            node = tree.nodeForHandle(handle);
        }

        ~HostScroller() { tree.destroyAll(); }

        HostScroller(const HostScroller &) = delete;

        HostScroller &operator=(const HostScroller &) = delete;

        uint32_t create(const std::string &json) { return tree.createPrimitive("box", json.c_str(), json.size()); }

        uint32_t appendBox(const std::string &json) {
            const uint32_t child = create(json);
            tree.appendChild(handle, child);

            return child;
        }

        void setProps(const std::string &json) { tree.setProps(handle, json.c_str(), json.size()); }

        void settle() {
            tree.layout().calculate(tree.root(), 400.0f, 300.0f);
            tree.layout().takeDirty();
            tree.takeRedrawRequest();
        }
    };
}

#endif
