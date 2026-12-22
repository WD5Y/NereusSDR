// no-port-check: NereusSDR-original test observability; no DSP logic copied.
// Thin wrappers over the test-build channel probes in channel.c, so this test
// unit resolves the channel table through NereusCore instead of pulling a
// second WDSP copy from wdsp_static.

int NereusChannelExchange(int channel);
int NereusChannelDownflag(int channel);
int NereusChannelExecBypass(int channel);
int NereusChannelFlushflag(int channel);
void NereusChannelClearFlushflag(int channel);

int nereus_channel_exchange(int channel)
{
    return NereusChannelExchange(channel);
}

int nereus_channel_downflag(int channel)
{
    return NereusChannelDownflag(channel);
}

int nereus_channel_exec_bypass(int channel)
{
    return NereusChannelExecBypass(channel);
}

int nereus_channel_flushflag(int channel)
{
    return NereusChannelFlushflag(channel);
}

// Frees a drain left waiting for a flush that already ran, so a failing
// test can end instead of hanging.
void nereus_channel_clear_flushflag(int channel)
{
    NereusChannelClearFlushflag(channel);
}
