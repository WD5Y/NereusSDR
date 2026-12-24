// =================================================================
// src/core/platform/ProcessPriority.cpp  (NereusSDR)
// =================================================================
// no-port-check: NereusSDR-original. No upstream port.
// See ProcessPriority.h for the contract and rationale.
// =================================================================
#include "core/platform/ProcessPriority.h"

#include <QDebug>
#include <QLoggingCategory>
#include <QStringList>

#include <mutex>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <cerrno>
#include <cstring>
#include <sys/resource.h>
#endif

namespace NereusSDR {

namespace {

Q_LOGGING_CATEGORY(lcProcessPriority, "nereussdr.process_priority")

struct SavedPriority {
    bool cpuChanged{false};
    bool gpuChanged{false};
#ifdef Q_OS_WIN
    DWORD savedCpuClass{0};
    int savedGpuClass{0};
#else
    int savedCpuNice{0};
#endif
};

std::mutex g_priorityMutex;
SavedPriority g_savedPriority;

#ifdef Q_OS_WIN

// D3DKMT_SCHEDULINGPRIORITYCLASS values (d3dkmthk.h).  The functions
// are resolved from gdi32 at run time so older Windows builds simply
// report GPU priority as unsupported instead of failing to load.
constexpr int kGpuClassHigh = 4;
constexpr int kGpuClassRealtime = 5;

using D3dKmtSetProcessPriorityClassFn = LONG (WINAPI*)(HANDLE, int);
using D3dKmtGetProcessPriorityClassFn = LONG (WINAPI*)(HANDLE, int*);

struct GpuPriorityApi {
    D3dKmtSetProcessPriorityClassFn set{nullptr};
    D3dKmtGetProcessPriorityClassFn get{nullptr};
    bool available{false};
};

const GpuPriorityApi& gpuPriorityApi()
{
    static const GpuPriorityApi api = [] {
        GpuPriorityApi result;
        const HMODULE gdi = GetModuleHandleW(L"gdi32.dll");
        if (gdi != nullptr) {
            result.set = reinterpret_cast<D3dKmtSetProcessPriorityClassFn>(
                GetProcAddress(gdi, "D3DKMTSetProcessSchedulingPriorityClass"));
            result.get = reinterpret_cast<D3dKmtGetProcessPriorityClassFn>(
                GetProcAddress(gdi, "D3DKMTGetProcessSchedulingPriorityClass"));
        }
        result.available = result.set != nullptr && result.get != nullptr;
        return result;
    }();
    return api;
}

int cpuPriorityRank(DWORD priorityClass)
{
    switch (priorityClass) {
    case IDLE_PRIORITY_CLASS:         return 0;
    case BELOW_NORMAL_PRIORITY_CLASS: return 1;
    case NORMAL_PRIORITY_CLASS:       return 2;
    case ABOVE_NORMAL_PRIORITY_CLASS: return 3;
    case HIGH_PRIORITY_CLASS:         return 4;
    case REALTIME_PRIORITY_CLASS:     return 5;
    default:                          return -1;
    }
}

#endif // Q_OS_WIN

QString buildDetail(const ProcessPriorityStatus& status)
{
    QStringList parts;
#ifdef Q_OS_WIN
    parts << (status.cpuHigh ? QStringLiteral("CPU priority: High")
                             : QStringLiteral("CPU priority: Normal"));
    if (status.gpuSupported) {
        parts << (status.gpuHigh ? QStringLiteral("GPU priority: High")
                                 : QStringLiteral("GPU priority: Normal"));
    } else {
        parts << QStringLiteral("GPU priority: not available on this system");
    }
#else
    parts << (status.cpuHigh ? QStringLiteral("CPU priority: raised")
                             : QStringLiteral("CPU priority: normal"));
    parts << QStringLiteral("GPU priority is only available on Windows");
#endif
    return parts.join(QStringLiteral("; "));
}

} // namespace

ProcessPriorityStatus queryProcessPriorityStatus()
{
    std::lock_guard<std::mutex> lock(g_priorityMutex);
    ProcessPriorityStatus status;
#ifdef Q_OS_WIN
    const DWORD cpuClass = GetPriorityClass(GetCurrentProcess());
    status.cpuHigh = cpuPriorityRank(cpuClass) >= cpuPriorityRank(HIGH_PRIORITY_CLASS);

    const GpuPriorityApi& api = gpuPriorityApi();
    status.gpuSupported = api.available;
    if (api.available) {
        int gpuClass = 0;
        if (api.get(GetCurrentProcess(), &gpuClass) == 0) {
            status.gpuHigh = gpuClass >= kGpuClassHigh;
        }
    }
#else
    errno = 0;
    const int niceValue = getpriority(PRIO_PROCESS, 0);
    status.cpuHigh = (niceValue != -1 || errno == 0) && niceValue <= -10;
    status.gpuSupported = false;
#endif
    status.detail = buildDetail(status);
    return status;
}

ProcessPriorityStatus setHighProcessPriority(bool enabled)
{
    std::lock_guard<std::mutex> lock(g_priorityMutex);
    ProcessPriorityStatus status;
#ifdef Q_OS_WIN
    const HANDLE process = GetCurrentProcess();
    const DWORD currentCpu = GetPriorityClass(process);
    const int currentCpuRank = cpuPriorityRank(currentCpu);
    const int highRank = cpuPriorityRank(HIGH_PRIORITY_CLASS);

    const GpuPriorityApi& api = gpuPriorityApi();
    status.gpuSupported = api.available;
    int currentGpuClass = 0;
    bool haveGpuClass = false;
    if (api.available && api.get(process, &currentGpuClass) == 0) {
        haveGpuClass = true;
    }

    if (enabled) {
        if (currentCpuRank >= highRank) {
            status.cpuHigh = true;
        } else {
            if (!g_savedPriority.cpuChanged) {
                g_savedPriority.savedCpuClass = currentCpu;
            }
            if (SetPriorityClass(process, HIGH_PRIORITY_CLASS)) {
                g_savedPriority.cpuChanged = true;
                status.cpuHigh = true;
            } else {
                const DWORD error = GetLastError();
                status.detail = QStringLiteral("CPU priority could not be raised (Windows error %1).")
                                    .arg(error);
                qCWarning(lcProcessPriority).noquote() << status.detail;
            }
        }

        if (api.available && haveGpuClass) {
            if (currentGpuClass >= kGpuClassHigh) {
                status.gpuHigh = true;
            } else {
                if (!g_savedPriority.gpuChanged) {
                    g_savedPriority.savedGpuClass = currentGpuClass;
                }
                const LONG result = api.set(process, kGpuClassHigh);
                if (result == 0) {
                    g_savedPriority.gpuChanged = true;
                    status.gpuHigh = true;
                } else {
                    const QString gpuError =
                        QStringLiteral("GPU priority could not be raised (status %1).").arg(result);
                    status.detail = status.detail.isEmpty()
                        ? gpuError : status.detail + QLatin1Char(' ') + gpuError;
                    qCWarning(lcProcessPriority).noquote() << gpuError;
                }
            }
        }
    } else {
        if (g_savedPriority.cpuChanged) {
            if (SetPriorityClass(process, g_savedPriority.savedCpuClass)) {
                g_savedPriority.cpuChanged = false;
            } else {
                const DWORD error = GetLastError();
                status.detail = QStringLiteral("CPU priority could not be restored (Windows error %1).")
                                    .arg(error);
                qCWarning(lcProcessPriority).noquote() << status.detail;
            }
        }
        if (g_savedPriority.gpuChanged && api.available) {
            const LONG result = api.set(process, g_savedPriority.savedGpuClass);
            if (result == 0) {
                g_savedPriority.gpuChanged = false;
            } else {
                const QString gpuError =
                    QStringLiteral("GPU priority could not be restored (status %1).").arg(result);
                status.detail = status.detail.isEmpty()
                    ? gpuError : status.detail + QLatin1Char(' ') + gpuError;
                qCWarning(lcProcessPriority).noquote() << gpuError;
            }
        }

        const DWORD afterCpu = GetPriorityClass(process);
        status.cpuHigh = cpuPriorityRank(afterCpu) >= highRank;
        if (api.available) {
            int afterGpuClass = 0;
            if (api.get(process, &afterGpuClass) == 0) {
                status.gpuHigh = afterGpuClass >= kGpuClassHigh;
            }
        }
    }
#else
    errno = 0;
    const int currentNice = getpriority(PRIO_PROCESS, 0);
    const bool haveCurrent = currentNice != -1 || errno == 0;
    if (enabled) {
        if (haveCurrent && currentNice <= -10) {
            status.cpuHigh = true;
        } else {
            if (!g_savedPriority.cpuChanged && haveCurrent) {
                g_savedPriority.savedCpuNice = currentNice;
            }
            if (setpriority(PRIO_PROCESS, 0, -10) == 0) {
                g_savedPriority.cpuChanged = true;
                status.cpuHigh = true;
            } else {
                status.detail = QStringLiteral("CPU priority could not be raised (%1).")
                                    .arg(QString::fromLocal8Bit(std::strerror(errno)));
            }
        }
    } else {
        if (g_savedPriority.cpuChanged) {
            if (setpriority(PRIO_PROCESS, 0, g_savedPriority.savedCpuNice) == 0) {
                g_savedPriority.cpuChanged = false;
            } else {
                status.detail = QStringLiteral("CPU priority could not be restored (%1).")
                                    .arg(QString::fromLocal8Bit(std::strerror(errno)));
            }
        }
        errno = 0;
        const int afterNice = getpriority(PRIO_PROCESS, 0);
        status.cpuHigh = (afterNice != -1 || errno == 0) && afterNice <= -10;
    }
    status.gpuSupported = false;
#endif

    if (status.detail.isEmpty()) {
        status.detail = buildDetail(status);
    } else {
        status.detail = buildDetail(status) + QLatin1Char(' ') + status.detail;
    }
    return status;
}

} // namespace NereusSDR
