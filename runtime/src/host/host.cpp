#include "creact/creact.hpp"

#include "diagnostics/log.h"
#include "host/api_guard.h"
#include "host/host_factory.h"
#include "host/host_impl.h"

#include <functional>
#include <string>
#include <string_view>
#include <utility>

namespace creact {
    Host::Host(CreateInfo info) : handle_(createHost(std::move(info))) {
    }

    Host::~Host() {
        creact_host_destroy(handle_);
    }

    Host::Host(Host &&other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {
    }

    Host &Host::operator=(Host &&other) noexcept {
        if (this != &other) {
            creact_host_destroy(handle_);
            handle_ = std::exchange(other.handle_, nullptr);
        }

        return *this;
    }

    void Host::tick(float dt) {
        creact_host_tick(handle_, dt);
    }

    void Host::renderFrame(int framebufferW, int framebufferH) {
        creact_host_render_frame(handle_, framebufferW, framebufferH);
    }

    void Host::renderInto(void *commandBuffer, void *colorTarget, int framebufferW, int framebufferH) {
        creact_host_render_into(handle_, commandBuffer, colorTarget, framebufferW, framebufferH);
    }

    bool Host::handleEvent(const creact_event &event) {
        return creact_host_handle_event(handle_, &event);
    }

    bool Host::needsRedraw() const {
        return creact_host_needs_redraw(handle_);
    }

    void Host::requestRedraw() {
        creact_host_request_redraw(handle_);
    }

    float Host::nextDeadlineSeconds() const {
        return creact_host_next_deadline(handle_);
    }

    void Host::resize(int w, int h, float scale) {
        creact_host_resize(handle_, w, h, scale);
    }

    void Host::setSafeArea(float top, float right, float bottom, float left) {
        creact_host_set_safe_area(handle_, top, right, bottom, left);
    }

    void Host::setSoftKeyboardInset(float bottom) {
        creact_host_set_soft_keyboard_inset(handle_, bottom);
    }

    void Host::setColorScheme(creact_color_scheme scheme) {
        creact_host_set_color_scheme(handle_, scheme);
    }

    void Host::setPlatformConventions(const PlatformConventions &conventions) {
        if (!handle_) return;

        guarded(handle_, "Host::setPlatformConventions", [&] { handle_->setPlatformConventions(conventions); });
    }

    void Host::invalidateTexture(const std::string &asset) {
        if (handle_) guarded(handle_, "Host::invalidateTexture", [&] { handle_->invalidateTexture(asset); });
    }

    void Host::pushEvent(std::string_view json) {
        creact_host_push_event(handle_, json.data(), json.size());
    }

    void Host::setOpen(bool open) {
        creact_host_set_open(handle_, open);
    }

    bool Host::isOpen() const {
        return creact_host_is_open(handle_);
    }

    void Host::reload() {
        creact_host_reload(handle_);
    }

    uint32_t Host::reloadCount() const {
        return creact_host_reload_count(handle_);
    }

    bool Host::ok() const {
        return creact_host_ok(handle_);
    }

    const char *Host::lastError() const {
        return creact_host_last_error(handle_);
    }

    void Host::adoptRouter(std::unique_ptr<IBridgeRouter> r) {
        if (handle_) guarded(handle_, "Host::adoptRouter", [&] { handle_->adoptRouter(std::move(r)); });
    }

    void Host::adoptAssetSource(std::unique_ptr<IAssetSource> s) {
        if (handle_) guarded(handle_, "Host::adoptAssetSource", [&] { handle_->adoptAssetSource(std::move(s)); });
    }

    void Host::surfaceLost() {
        creact_host_surface_lost(handle_);
    }

    bool Host::surfaceRestored(void *nativeWindow) {
        return creact_host_surface_restored(handle_, nativeWindow);
    }

    void setLogSink(std::function<void(creact_log_level, const char *)> sink) {
        guarded(nullptr, "creact::setLogSink", [&] {
            if (!sink) {
                diag::setLogSink({});

                return;
            }

            diag::setLogSink([sink = std::move(sink)](diag::LogLevel level, const char *message) {
                sink(static_cast<creact_log_level>(level), message);
            });
        });
    }

    void setLogLevel(creact_log_level minLevel) {
        creact_set_log_level(minLevel);
    }
}
