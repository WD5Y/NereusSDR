// no-port-check: NereusSDR-original test observability and RED cleanup.
// No calibration or correction logic is replaced. The IQC lock remains
// independent of CALCC's update lock, even in the production deadlock.
// The probes that touch WDSP's private channel/TXA tables live in WDSP
// itself (NEREUS_BUILD_TESTS) and are reached through NereusCore, so this
// unit does not pull a second WDSP copy from wdsp_static.

extern int NereusPsIqcState(int channel);
extern int NereusPsStopAndRearm(int channel);
extern int NereusPsNativeQuiescent(int channel);
extern void StopTXAiqcQuiescent(int channel);

int nereus_ps_iqc_state(int channel)
{
    return NereusPsIqcState(channel);
}

void nereus_ps_release_parked_ramp(int channel)
{
    // An independent cleanup path, never the behavior under test: clear
    // IQC busy without taking the CALCC lock, so RED can finish and report.
    StopTXAiqcQuiescent(channel);
}

// Groups the actual native calls under CALCC's recursive lock so the calc
// worker cannot observe the transient suspension flag between Off and rearm.
// The production functions, ownership and epoch changes remain unchanged.
int nereus_ps_stop_and_rearm(int channel)
{
    return NereusPsStopAndRearm(channel);
}

// Flush completion is stronger than channel state=0: the normal flush worker
// sets exec_bypass. SetChannelState's no-samples timeout does not set that bit.
int nereus_ps_native_quiescent(int channel)
{
    return NereusPsNativeQuiescent(channel);
}
