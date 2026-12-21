#ifndef CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONT_PLATFORM_H
#define CREACT_RENDER_BACKEND_TEXT_SYSTEM_FONT_PLATFORM_H

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(_WIN32)
#define CREACT_FONTS_WINDOWS 1
#elif defined(__ANDROID__)
#define CREACT_FONTS_ANDROID 1
#elif defined(__APPLE__) && TARGET_OS_IPHONE
#define CREACT_FONTS_IOS 1
#elif defined(__APPLE__)
#define CREACT_FONTS_MACOS 1
#else
#define CREACT_FONTS_LINUX 1
#endif

#endif
