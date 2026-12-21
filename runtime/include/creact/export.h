#ifndef CREACT_EXPORT_H
#define CREACT_EXPORT_H

#if defined(CREACT_SHARED)
#if defined(_WIN32)
#if defined(CREACT_BUILDING)
#define CREACT_API __declspec(dllexport)
#else
#define CREACT_API __declspec(dllimport)
#endif
#else
#define CREACT_API __attribute__((visibility("default")))
#endif
#else
#define CREACT_API
#endif

#endif
