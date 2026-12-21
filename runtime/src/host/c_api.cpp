#include "creact/creact.h"
#include "creact/version.h"

#include "diagnostics/boot_timing.h"
#include "diagnostics/log.h"
#include "host/api_guard.h"
#include "host/c_boundary.h"
#include "host/c_conventions.h"
#include "host/c_create.h"
#include "host/host_factory.h"
#include "host/host_impl.h"

#include <optional>
#include <string>
#include <string_view>

using creact::guarded;

namespace {
    static_assert(int(creact::diag::LogLevel::Debug) == CREACT_LOG_LEVEL_DEBUG);
    static_assert(int(creact::diag::LogLevel::Info) == CREACT_LOG_LEVEL_INFO);
    static_assert(int(creact::diag::LogLevel::Warn) == CREACT_LOG_LEVEL_WARN);
    static_assert(int(creact::diag::LogLevel::Error) == CREACT_LOG_LEVEL_ERROR);

    creact_host *mutableHost(const creact_host *host) {
        return const_cast<creact_host *>(host);
    }
}

extern "C" {
uint32_t creact_version(void) {
    return CREACT_VERSION;
}

void creact_set_log_sink(creact_log_fn fn, void *user) {
    guarded(nullptr, "creact_set_log_sink", [&] {
        if (!fn) {
            creact::diag::setLogSink({});

            return;
        }

        creact::diag::setLogSink([fn, user](creact::diag::LogLevel level, const char *message) {
            fn(user, static_cast<int32_t>(level), message);
        });
    });
}

void creact_set_log_level(int32_t min_level) {
    creact::diag::setMinLogLevel(static_cast<creact::diag::LogLevel>(min_level));
}

void creact_report_timing(const char *label) {
    guarded(nullptr, "creact_report_timing", [&] { creact::diag::reportPhases(label ? label : "app"); });
}

creact_host *creact_host_create(const creact_host_create_info *info) {
    return creact::createFromCInfo(info);
}

void creact_host_destroy(creact_host *host) {
    guarded(nullptr, "creact_host_destroy", [&] { creact::destroyHost(host); });
}

bool creact_host_ok(const creact_host *host) {
    return host && host->ok();
}

const char *creact_host_last_error(const creact_host *host) {
    return host ? host->lastError() : creact::lastCreateFailure();
}

void creact_host_tick(creact_host *host, float dt) {
    if (host) guarded(host, "creact_host_tick", [&] { host->tick(dt); });
}

void creact_host_render_frame(creact_host *host, int32_t framebuffer_w, int32_t framebuffer_h) {
    if (host) guarded(host, "creact_host_render_frame", [&] { host->renderFrame(framebuffer_w, framebuffer_h); });
}

void creact_host_render_into(creact_host *host, void *command_buffer, void *color_target, int32_t framebuffer_w,
                             int32_t framebuffer_h) {
    if (!host) return;

    guarded(host, "creact_host_render_into",
            [&] { host->renderInto(command_buffer, color_target, framebuffer_w, framebuffer_h); });
}

bool creact_host_handle_event(creact_host *host, const creact_event *event) {
    if (!host || !event) return false;

    return guarded(host, "creact_host_handle_event", false, [&] { return host->handleEvent(*event); });
}

bool creact_host_needs_redraw(const creact_host *host) {
    return host && host->needsRedraw();
}

void creact_host_request_redraw(creact_host *host) {
    if (host) host->requestRedraw();
}

float creact_host_next_deadline(const creact_host *host) {
    if (!host) return 0.0f;

    return guarded(mutableHost(host), "creact_host_next_deadline", 0.0f, [&] { return host->nextDeadlineSeconds(); });
}

void creact_host_resize(creact_host *host, int32_t w, int32_t h, float scale) {
    if (host) guarded(host, "creact_host_resize", [&] { host->resize(w, h, scale); });
}

void creact_host_set_safe_area(creact_host *host, float top, float right, float bottom, float left) {
    if (host) guarded(host, "creact_host_set_safe_area", [&] { host->setSafeArea({top, right, bottom, left}); });
}

void creact_host_set_soft_keyboard_inset(creact_host *host, float bottom) {
    if (host) guarded(host, "creact_host_set_soft_keyboard_inset", [&] { host->setSoftKeyboardInset(bottom); });
}

void creact_host_set_color_scheme(creact_host *host, int32_t scheme) {
    if (host) guarded(host, "creact_host_set_color_scheme", [&] { host->setColorScheme(scheme); });
}

void creact_host_set_platform_conventions(creact_host *host, const creact_platform_conventions *conventions) {
    if (!host) return;

    guarded(host, "creact_host_set_platform_conventions", [&] {
        std::string error;
        std::string problems;
        std::optional<creact::PlatformConventions> cxx = creact::PlatformConventions{};
        if (conventions) cxx = creact::convertPlatformConventions(conventions, &problems, &error);
        if (!cxx) {
            host->recordFailure("creact_host_set_platform_conventions: " + error);

            return;
        }

        if (!problems.empty()) host->recordFailure("creact_host_set_platform_conventions: " + problems);

        host->setPlatformConventions(*cxx);
    });
}

void creact_host_push_event(creact_host *host, const char *json, size_t len) {
    if (!host || !json) return;

    guarded(nullptr, "creact_host_push_event", [&] { host->pushEvent(std::string_view(json, len)); });
}

void creact_host_set_open(creact_host *host, bool open) {
    if (host) host->setOpen(open);
}

bool creact_host_is_open(const creact_host *host) {
    return host && host->isOpen();
}

void creact_host_reload(creact_host *host) {
    if (host) host->requestReload();
}

uint32_t creact_host_reload_count(const creact_host *host) {
    return host ? host->reloadCount() : 0u;
}

void creact_host_surface_lost(creact_host *host) {
    if (host) guarded(host, "creact_host_surface_lost", [&] { host->surfaceLost(); });
}

bool creact_host_surface_restored(creact_host *host, void *native_window) {
    if (!host) return false;

    return guarded(host, "creact_host_surface_restored", false, [&] { return host->surfaceRestored(native_window); });
}

void creact_host_invalidate_texture(creact_host *host, const char *asset) {
    if (!host) return;

    guarded(host, "creact_host_invalidate_texture", [&] { host->invalidateTexture(creact::orEmpty(asset)); });
}
}
