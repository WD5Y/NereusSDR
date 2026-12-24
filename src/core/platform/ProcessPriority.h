// =================================================================
// src/core/platform/ProcessPriority.h  (NereusSDR)
// =================================================================
// no-port-check: NereusSDR-original. No upstream port.
//
// Optional high scheduling priority for this NereusSDR process on both
// the CPU and the GPU.  Used by Setup > General > Options.
//
// Windows:
//   CPU  SetPriorityClass(HIGH_PRIORITY_CLASS)  (Task Manager "High",
//        above Normal and Below Normal; Realtime is deliberately not
//        used because it can starve the audio driver and desktop).
//   GPU  D3DKMTSetProcessSchedulingPriorityClass(HIGH)  (the WDDM
//        process scheduling priority class, one step below Realtime).
//   The previous classes are recorded the first time the option is
//   enabled and restored when it is turned off.
//
// Linux / macOS:
//   CPU  setpriority(PRIO_PROCESS, 0, -10), soft-failing when the
//        system refuses the negative nice value; restored on disable.
//   GPU  No portable process GPU scheduling priority; reported as
//        unsupported.
// =================================================================
#pragma once

#include <QString>
#include <QtGlobal>

#include "core/NereusCoreExport.h"

namespace NereusSDR {

struct ProcessPriorityStatus {
    bool cpuHigh{false};
    bool gpuHigh{false};
    bool gpuSupported{false};
    QString detail;
};

/// Read the process's current CPU and GPU scheduling priority classes
/// without changing anything.
NEREUS_CORE_EXPORT ProcessPriorityStatus queryProcessPriorityStatus();

/// Enable or disable the high CPU/GPU scheduling priority.  Enabling
/// records the previous classes (only once, so repeated calls do not
/// overwrite the saved state); disabling restores them.  Failures are
/// reported in the returned status, never by throwing.
NEREUS_CORE_EXPORT ProcessPriorityStatus setHighProcessPriority(bool enabled);

} // namespace NereusSDR
