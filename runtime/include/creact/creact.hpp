#ifndef CREACT_CREACT_HPP
#define CREACT_CREACT_HPP

#include "creact/assets.hpp"
#include "creact/creact.h"
#include "creact/export.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace creact {
    class CREACT_API IBridgeRouter {
    public:
        virtual ~IBridgeRouter() = default;

        virtual void onDispatch(std::string_view json) = 0;

        virtual void onQuery(std::string name, std::string payload, std::function<void(bool, std::string)> done) = 0;
    };

    struct SystemColors {
        uint32_t canvasRgba = 0;
        uint32_t canvasTextRgba = 0;
        uint32_t highlightRgba = 0;
        uint32_t highlightTextRgba = 0;
        uint32_t linkTextRgba = 0;
        uint32_t grayTextRgba = 0;
        uint32_t buttonFaceRgba = 0;
        uint32_t buttonTextRgba = 0;

        bool operator==(const SystemColors &) const = default;
    };

    struct PlatformConventions {
        float wheelLinesPerNotch = 0.0f;
        float wheelCharsPerNotch = 0.0f;
        float wheelLinePx = 0.0f;
        bool preciseScrolling = false;
        int doubleClickMs = 0;
        float doubleClickDistancePx = 0.0f;
        float dragThresholdPx = 0.0f;
        float touchSlopPx = 0.0f;
        int longPressMs = 0;
        int caretBlinkMs = 0;
        int caretBlinkTimeoutMs = 0;
        float caretWidthPx = 0.0f;
        int keyRepeatDelayMs = 0;
        int keyRepeatIntervalMs = 0;
        creact_keymap keymap = CREACT_KEYMAP_DEFAULT;
        creact_scroll_profile scrollProfile = CREACT_SCROLL_PROFILE_DEFAULT;
        creact_scrollbar_style scrollbarStyle = CREACT_SCROLLBAR_DEFAULT;
        creact_pointer_kind primaryPointer = CREACT_POINTER_DEFAULT;
        creact_hover_kind primaryHover = CREACT_HOVER_DEFAULT;
        uint32_t anyPointer = 0;
        creact_hover_kind anyHover = CREACT_HOVER_DEFAULT;
        creact_color_scheme colorScheme = CREACT_COLOR_SCHEME_LIGHT;
        creact_contrast contrast = CREACT_CONTRAST_DEFAULT;
        bool forcedColors = false;
        bool reducedMotion = false;
        bool reducedTransparency = false;
        float animationScale = 0.0f;
        float textScale = 0.0f;
        uint32_t accentRgba = 0;
        uint32_t accentTextRgba = 0;
        std::string platform;
        std::string fontSans;
        std::string fontSerif;
        std::string fontMono;
        std::string fontEmoji;
        std::string locale;
        std::vector<std::string> languages;
        std::string timeZone;
        std::string fontSansFile;
        std::string fontSerifFile;
        std::string fontMonoFile;
        std::string fontEmojiFile;
        creact_focus_ring focusRing = CREACT_FOCUS_RING_DEFAULT;
        creact_key_repeat keyRepeat = CREACT_KEY_REPEAT_DEFAULT;
        SystemColors systemColors;

        bool operator==(const PlatformConventions &) const = default;
    };

    struct HttpHeader {
        std::string name;
        std::string value;

        bool operator==(const HttpHeader &) const = default;
    };

    struct HttpRequest {
        std::string method;
        std::string url;
        std::vector<HttpHeader> headers;
        std::vector<uint8_t> body;
        creact_http_redirect redirect = CREACT_HTTP_REDIRECT_FOLLOW;
        int32_t timeoutMs = 0;
    };

    struct HttpResponse {
        int32_t status = 0;
        std::string statusText;
        std::string url;
        std::vector<HttpHeader> headers;
        std::vector<uint8_t> body;
        bool redirected = false;
        std::string error;
    };

    struct WebSocketEvent {
        enum class Type { Open, Message, Close };

        Type type = Type::Close;

        std::string protocol;
        std::string extensions;

        std::vector<uint8_t> data;
        bool binary = false;

        int32_t code = 1006;
        std::string reason;
        bool wasClean = false;
    };

    struct WebSocketSink {
        std::function<bool(uint64_t id, const std::string &url, const std::vector<std::string> &protocols,
                           std::function<void(WebSocketEvent)> onEvent)>
            connect;

        std::function<bool(uint64_t id, std::span<const uint8_t> data, bool binary)> send;

        std::function<void(uint64_t id, int32_t code, const std::string &reason)> close;
    };

    class CREACT_API Module {
    public:
        explicit Module(const creact_module *raw) : raw_(raw) {}

        const creact_module *raw() const { return raw_; }

        std::string_view name() const;

        bool operator==(const Module &) const = default;

    private:
        const creact_module *raw_ = nullptr;
    };

    class CREACT_API Host {
    public:
        struct CreateInfo {
            void *nativeWindow = nullptr;

            void *nativeDevice = nullptr;

            void *nativeQueue = nullptr;

            uint32_t nativeDeviceFlags = 0;

            creact_render_backend backend = CREACT_RENDER_BACKEND_AUTO;

            int logicalWidth = 0;

            int logicalHeight = 0;

            float deviceScale = 1.0f;

            std::string assetsRoot;

            IAssetSource *assetSource = nullptr;

            IBridgeRouter *router = nullptr;

            std::function<void *(const std::string &)> resolveNativeTexture;

            std::function<uintptr_t(const std::string &)> resolveGLTexture;

            std::function<int32_t(creact_button_role)> resolveButton;

            bool enableHotReload = false;

            std::string bundleCachePath;

            std::string bundleBytecodePath;

            size_t jsMemoryLimitBytes = 0;

            PlatformConventions conventions;

            std::string storageDir;

            bool windowFocused = true;
            bool windowHidden = false;

            std::vector<Module> modules;

            std::vector<Module> availableModules;
        };

        explicit Host(CreateInfo info);

        ~Host();

        Host(Host &&other) noexcept;

        Host &operator=(Host &&other) noexcept;

        Host(const Host &) = delete;

        Host &operator=(const Host &) = delete;

        void tick(float dt);

        void renderFrame(int framebufferW, int framebufferH);

        void renderInto(void *commandBuffer, void *colorTarget, int framebufferW, int framebufferH);

        bool handleEvent(const creact_event &event);

        bool needsRedraw() const;

        void requestRedraw();

        float nextDeadlineSeconds() const;

        void setCursorSink(std::function<void(creact_cursor)> sink);

        void
        setTextInputSink(std::function<void(bool active, float x, float y, float w, float h, float caretOffsetX)> sink);

        using ClipboardReadDone = std::function<void(std::optional<std::string> text)>;

        void setClipboard(std::function<bool(std::string_view text)> write,
                          std::function<void(ClipboardReadDone done)> read);

        void setPrimarySelection(std::function<bool(std::string_view text)> write,
                                 std::function<void(ClipboardReadDone done)> read);

        void setOpenUrl(std::function<bool(const std::string &url)> sink);

        void setRandom(std::function<bool(std::span<uint8_t> out)> sink);

        using HttpDone = std::function<void(HttpResponse response)>;

        void setHttp(std::function<void(uint64_t id, HttpRequest request, HttpDone done)> fetch,
                     std::function<void(uint64_t id)> cancel = {});

        void setWebSocket(WebSocketSink sink);

        void setWake(std::function<void()> wake);

        void setTimeZoneOffset(std::function<std::optional<int32_t>(double utcMs)> minutesEast);

        void resize(int w, int h, float scale);

        void setSafeArea(float top, float right, float bottom, float left);

        void setSoftKeyboardInset(float bottom);

        void setColorScheme(creact_color_scheme scheme);

        void setPlatformConventions(const PlatformConventions &conventions);

        void invalidateTexture(const std::string &asset);

        void pushEvent(std::string_view json);

        void setOpen(bool open);

        bool isOpen() const;

        void reload();

        uint32_t reloadCount() const;

        [[nodiscard]] bool ok() const;

        const char *lastError() const;

        void adoptRouter(std::unique_ptr<IBridgeRouter> r);

        void adoptAssetSource(std::unique_ptr<IAssetSource> s);

        void surfaceLost();

        bool surfaceRestored(void *nativeWindow = nullptr);

        creact_host *raw() const { return handle_; }

    private:
        creact_host *handle_ = nullptr;
    };

    CREACT_API void setLogSink(std::function<void(creact_log_level, const char *)> sink);

    CREACT_API void setLogLevel(creact_log_level minLevel);
}

#endif
