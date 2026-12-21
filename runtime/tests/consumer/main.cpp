#include <creact/creact.h>
#include <creact/modules/browser_layout.h>

#include <cstring>

int main() {
    creact_set_log_sink(nullptr, nullptr);

    return std::strcmp(creact_module_name(creact_module_browser_layout()), "browser-layout") == 0 ? 0 : 1;
}
