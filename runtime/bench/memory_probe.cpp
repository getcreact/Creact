#include "memory_probe.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#endif

namespace creact::bench {
#if defined(_WIN32)
    namespace {
        constexpr double kFileTimeUnitsPerMs = 10000.0;

        int64_t fileTimeUnits(const FILETIME &time) {
            ULARGE_INTEGER value;
            value.LowPart = time.dwLowDateTime;
            value.HighPart = time.dwHighDateTime;

            return int64_t(value.QuadPart);
        }

        using Microsoft::WRL::ComPtr;

        bool isSoftwareAdapter(IDXGIAdapter1 *adapter) {
            DXGI_ADAPTER_DESC1 desc{};

            return FAILED(adapter->GetDesc1(&desc)) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
        }

        int64_t segmentUsage(IDXGIAdapter3 *adapter, DXGI_MEMORY_SEGMENT_GROUP segment) {
            DXGI_QUERY_VIDEO_MEMORY_INFO info{};
            if (FAILED(adapter->QueryVideoMemoryInfo(0, segment, &info))) return 0;

            return int64_t(info.CurrentUsage);
        }

        bool addAdapterUsage(IDXGIAdapter1 *adapter, GpuMemory &total) {
            ComPtr<IDXGIAdapter3> adapter3;
            if (isSoftwareAdapter(adapter) || FAILED(adapter->QueryInterface(IID_PPV_ARGS(&adapter3)))) return false;

            total.localBytes += segmentUsage(adapter3.Get(), DXGI_MEMORY_SEGMENT_GROUP_LOCAL);
            total.nonLocalBytes += segmentUsage(adapter3.Get(), DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL);

            return true;
        }
    }

    std::optional<ProcessMemory> processMemory() {
        PROCESS_MEMORY_COUNTERS_EX counters{};
        counters.cb = sizeof(counters);
        auto *plain = reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&counters);
        if (!GetProcessMemoryInfo(GetCurrentProcess(), plain, sizeof(counters))) return std::nullopt;

        return ProcessMemory{
            int64_t(counters.PrivateUsage), int64_t(counters.WorkingSetSize), int64_t(counters.PeakPagefileUsage),
            int64_t(counters.PeakWorkingSetSize)
        };
    }

    std::optional<GpuMemory> gpuMemory() {
        ComPtr<IDXGIFactory1> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return std::nullopt;

        GpuMemory total;
        bool measured = false;
        ComPtr<IDXGIAdapter1> adapter;
        for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
            measured = addAdapterUsage(adapter.Get(), total) || measured;
        }

        if (!measured) return std::nullopt;

        return total;
    }

    std::optional<double> processUptimeMs() {
        FILETIME created, exited, kernel, user, now;
        if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) return std::nullopt;

        GetSystemTimePreciseAsFileTime(&now);

        return double(fileTimeUnits(now) - fileTimeUnits(created)) / kFileTimeUnitsPerMs;
    }
#else
    std::optional<ProcessMemory> processMemory() {
        return std::nullopt;
    }

    std::optional<GpuMemory> gpuMemory() {
        return std::nullopt;
    }

    std::optional<double> processUptimeMs() {
        return std::nullopt;
    }
#endif
}
