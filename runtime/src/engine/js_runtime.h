#ifndef CREACT_ENGINE_JS_RUNTIME_H
#define CREACT_ENGINE_JS_RUNTIME_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace creact {
    constexpr float kNoDeadlineSeconds = std::numeric_limits<float>::infinity();

    class IBridgeRouter;

    class IPrimitiveDriver;

    class IWebPlatform;

    struct InputDispatchResult {
        bool stopped = false;
        bool defaultPrevented = false;
    };

    class JSRuntime {
    public:
        struct Options {
            IPrimitiveDriver *driver = nullptr;
            IBridgeRouter *router = nullptr;
            size_t memoryLimit = 64 * 1024 * 1024;
            IWebPlatform *platform = nullptr;
            std::function<double()> clockMs;
        };

        explicit JSRuntime(Options opts);

        ~JSRuntime();

        JSRuntime(const JSRuntime &) = delete;

        JSRuntime &operator=(const JSRuntime &) = delete;

        bool init(std::string *error);

        bool evalBundle(std::string_view source, const char *filename, std::string *error);

        enum class BundleLoadPath {
            Source,
            Cache,
        };

        bool evalBundleCached(std::string_view source, const char *filename, const std::string &cachePath,
                              std::string *error, BundleLoadPath *loadPath = nullptr);

        bool evalBytecodeFile(const std::string &path, std::string *error);

        bool compileToBytecodeFile(std::string_view source, const char *filename, const std::string &outPath,
                                   std::string *error);

        void tick();

        float nextDeadlineSeconds() const;

        double nowMs() const;

        void pushEvent(std::string_view json);

        InputDispatchResult dispatchInputEvent(uint32_t handle, std::string_view eventJSON);

        bool wantsInputEvent(std::string_view type) const;

        void notifyLayout(bool layoutChanged);

        void shutdown();

        struct Impl;

    private:
        bool evalBytecode(std::span<const uint8_t> image, std::string *error);

        std::unique_ptr<Impl> impl_;
    };
}

#endif
