// no-port-check: NereusSDR-original test observability; no DSP logic copied.
// Reads the real CFC profile under the same lock used by its public setters.
#include "comm.h"

int nereus_copy_cfc_profile(int channel, double* compression, double* post_eq,
                            int capacity)
{
    return NereusCopyCfcProfile(channel, compression, post_eq, capacity);
}

// Test-only readback of the actual TXA settings, independent of Qt caches.
void nereus_read_tx_options(int channel, int* size, int* true_peak)
{
    if (size) { *size = NereusCfcFsize(channel); }
    if (true_peak) { *true_peak = NereusAlcTruePeak(channel); }
}
