/*  channel.c

This file is part of a program that implements a Software-Defined Radio.

Copyright (C) 2013, 2026 Warren Pratt, NR0V

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.

The author can be reached by email at  

warren@pratt.one

*/

#include "comm.h"

struct _ch ch[MAX_CHANNELS];

static void start_thread (int channel)
{
	int started;
	InterlockedBitTestAndSet (&ch[channel].main_alive, 0);
	started = _beginthread (wdspmain, 0, (void *)(uintptr_t)channel) != (uintptr_t)-1;
	// NereusSDR: _beginthread (and wdsp_beginthread) return -1 on failure;
	// teardown must not wait for a worker that never started.
	WdspWorkerStarted (channel, started);
	if (!started)
	{
		InterlockedBitTestAndReset (&ch[channel].main_alive, 0);
		SetEvent (ch[channel].iob.p->Evt_MainExited);
		InterlockedBitTestAndSet (&ch[channel].thread_failed, 0);
		dprintf ("WDSP:  channel %d:  its DSP thread could not be started\n", channel);
	}
}

static void pre_main_build (int channel)
{
	if (ch[channel].in_rate  >= ch[channel].dsp_rate)
		ch[channel].dsp_insize  = ch[channel].dsp_size * (ch[channel].in_rate  / ch[channel].dsp_rate);
	else
		ch[channel].dsp_insize  = ch[channel].dsp_size / (ch[channel].dsp_rate /  ch[channel].in_rate);

	if (ch[channel].out_rate >= ch[channel].dsp_rate)
		ch[channel].dsp_outsize = ch[channel].dsp_size * (ch[channel].out_rate / ch[channel].dsp_rate);
	else
		ch[channel].dsp_outsize = ch[channel].dsp_size / (ch[channel].dsp_rate / ch[channel].out_rate);

	if (ch[channel].in_rate  >= ch[channel].out_rate)
		ch[channel].out_size    = ch[channel].in_size  / (ch[channel].in_rate  / ch[channel].out_rate);
	else
		ch[channel].out_size    = ch[channel].in_size  * (ch[channel].out_rate /  ch[channel].in_rate);

	InterlockedBitTestAndReset (&ch[channel].flushflag, 0);
	InterlockedExchange (&ch[channel].thread_failed, 0);
	create_iobuffs (channel);
}

static void pre_main_destroy (int channel)
{
	IOB a = ch[channel].iob.p;
	InterlockedBitTestAndReset (&ch[channel].exchange, 0);
	// NereusSDR: clear run and set exec_bypass under csDSP, so a worker block
	// that already passed its exec_bypass check finishes with run still set
	// and never leaves through dexchange's _endthread holding csDSP.
	EnterCriticalSection (&ch[channel].csDSP);
	InterlockedBitTestAndReset (&ch[channel].run, 0);
	InterlockedBitTestAndSet (&a->exec_bypass, 0);
	LeaveCriticalSection (&ch[channel].csDSP);
	ReleaseSemaphore (a->Sem_BuffReady, 1, 0);
	WdspWaitWorkerExit (channel);
	if (a->flush_running)
	{
		InterlockedBitTestAndSet (&a->flush_bypass, 0);
		ReleaseSemaphore (a->Sem_Flush, 1, 0);
		WaitForSingleObject (a->Evt_FlushExited, INFINITE);
	}
}

static void post_main_destroy (int channel);

static void post_main_build (int channel)
{
	InterlockedBitTestAndSet (&ch[channel].run, 0);
	start_thread (channel);
	if (ch[channel].state == 1)
	 	InterlockedBitTestAndSet (&ch[channel].exchange, 0);
}

static void build_channel (int channel)
{
	pre_main_build (channel);
	create_main (channel);
	post_main_build (channel);
}

static int check_channel (int channel, int want_open)
{
	if (channel < 0 || channel >= MAX_CHANNELS)
		return WDSP_ERR_CHANNEL;
	if (want_open && !ch[channel].open)
		return WDSP_ERR_NOT_OPEN;
	if (!want_open && ch[channel].open)
		return WDSP_ERR_OPEN;
	return WDSP_OK;
}

static int check_type (int type)
{
	return (type == 0 || type == 1) ? WDSP_OK : WDSP_ERR_TYPE;
}

static int check_time (double time)
{
	return (time >= 0.0 && time <= 10.0) ? WDSP_OK : WDSP_ERR_PARAM;
}

static int whole_multiple (int a, int b)
{
	return (a >= b) ? (a % b == 0) : (b % a == 0);
}

static int derived_size (int size, int from_rate, int to_rate, long long* result)
{
	if (to_rate >= from_rate)
	{
		*result = (long long)size * (to_rate / from_rate);
		return 1;
	}
	*result = size / (from_rate / to_rate);
	return (size % (from_rate / to_rate)) == 0;
}

static long long max_ll (long long a, long long b)
{
	return (a > b) ? a : b;
}

static int check_config (int in_size, int dsp_size, int in_rate, int dsp_rate, int out_rate)
{
	const long long max_size = 1 << 24;
	long long dsp_insize, dsp_outsize, out_size, ring, zeros;
	if (in_size <= 0 || dsp_size <= 0)
		return WDSP_ERR_SIZE;
	if (in_rate <= 0 || dsp_rate <= 0 || out_rate <= 0)
		return WDSP_ERR_RATE;
	if (!is_pow2 (dsp_size) || dsp_size > WDSP_MAX_DSP_SIZE)
		return WDSP_ERR_SIZE;
	if (!whole_multiple (in_rate, dsp_rate) || !whole_multiple (out_rate, dsp_rate) || !whole_multiple (in_rate, out_rate))
		return WDSP_ERR_RATE;
	if (!derived_size (dsp_size, dsp_rate, in_rate,  &dsp_insize)
	 || !derived_size (dsp_size, dsp_rate, out_rate, &dsp_outsize)
	 || !derived_size (in_size,  in_rate,  out_rate, &out_size))
		return WDSP_ERR_SIZE;
	if (in_size > max_size || dsp_size > max_size || dsp_insize > max_size || dsp_outsize > max_size || out_size > max_size)
		return WDSP_ERR_SIZE;
	if (dsp_insize < 2 || dsp_outsize < 2 || out_size < 1 || (dsp_insize & 1) || (dsp_outsize & 1))
		return WDSP_ERR_SIZE;
	ring = DSP_MULT * max_ll (in_size, dsp_insize);
	if (ring % in_size || ring % dsp_insize)
		return WDSP_ERR_SIZE;
	ring  = DSP_MULT * max_ll (out_size, dsp_outsize);
	zeros = (DSP_MULT - 1) * max_ll (out_size, dsp_outsize);
	if (ring % out_size || ring % dsp_outsize || zeros % dsp_outsize)
		return WDSP_ERR_SIZE;
	return WDSP_OK;
}

int check_filter_nc (int channel, int type, int nc)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if (ch[channel].type != type)
		return WDSP_ERR_TYPE;
	if (!is_pow2 (nc) || nc > WDSP_MAX_NC)
		return WDSP_ERR_PARAM;
	return WDSP_OK;
}

int unit_open (int channel, int type)
{
	return channel >= 0 && channel < MAX_CHANNELS && ch[channel].open && ch[channel].type == type;
}

PORT
int OpenChannel (int channel, int in_size, int dsp_size, int input_samplerate, int dsp_rate, int output_samplerate, 
	int type, int state, double tdelayup, double tslewup, double tdelaydown, double tslewdown, int bfo)
{
	WdspCallerCheck (channel, WDSP_CALLER_OPEN_CHANNEL);	// NereusSDR (R-R3-39)
	int rc;
	if ((rc = check_channel (channel, 0)) != WDSP_OK)
		return rc;
	if ((rc = check_type (type)) != WDSP_OK)
		return rc;
	if ((rc = check_config (in_size, dsp_size, input_samplerate, dsp_rate, output_samplerate)) != WDSP_OK)
		return rc;
	if ((state != 0 && state != 1) || check_time (tdelayup) || check_time (tslewup) || check_time (tdelaydown) || check_time (tslewdown))
		return WDSP_ERR_PARAM;
	ch[channel].in_size = in_size;
	ch[channel].dsp_size = dsp_size;
	ch[channel].in_rate = input_samplerate;
	ch[channel].dsp_rate = dsp_rate;
	ch[channel].out_rate = output_samplerate;
	ch[channel].type = type;
	ch[channel].state = state;
	ch[channel].tdelayup = tdelayup;
	ch[channel].tslewup = tslewup;
	ch[channel].tdelaydown = tdelaydown;
	ch[channel].tslewdown = tslewdown;
	ch[channel].bfo = bfo;
	InterlockedBitTestAndReset (&ch[channel].exchange, 0);
	InitializeCriticalSectionAndSpinCount ( &ch[channel].csDSP, 2500 );
	InitializeCriticalSectionAndSpinCount ( &ch[channel].csEXCH,  2500 );
	build_channel (channel);
	if (_InterlockedAnd (&ch[channel].thread_failed, 3))
	{
		pre_main_destroy (channel);
		destroy_main (channel);
		post_main_destroy (channel);
		DeleteCriticalSection ( &ch[channel].csEXCH  );
		DeleteCriticalSection ( &ch[channel].csDSP );
		return WDSP_ERR_THREAD;
	}
	if (ch[channel].state)
	{
		InterlockedBitTestAndSet (&ch[channel].iob.p->slew.upflag, 0);
		InterlockedBitTestAndSet (&ch[channel].iob.ch_upslew, 0);
		InterlockedBitTestAndReset (&ch[channel].iob.p->exec_bypass, 0);
		InterlockedBitTestAndSet (&ch[channel].exchange, 0);
	}
	ch[channel].open = 1;
	return WDSP_OK;
}

static void post_main_destroy (int channel)
{
	destroy_iobuffs (channel);
}

PORT
int CloseChannel (int channel)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	ch[channel].open = 0;
	InterlockedBitTestAndReset (&ch[channel].exchange, 0);
	EnterCriticalSection (&ch[channel].csEXCH);
	LeaveCriticalSection (&ch[channel].csEXCH);
	pre_main_destroy (channel);
	destroy_main (channel);
	post_main_destroy (channel);
	DeleteCriticalSection ( &ch[channel].csEXCH  );
	DeleteCriticalSection ( &ch[channel].csDSP );
	return WDSP_OK;
}

#ifdef NEREUS_BUILD_TESTS
// Probe helpers for tst_wdsp_drain_timeout_flush. They live with the WDSP
// channel table so the test resolves them through NereusCore instead of
// pulling a second WDSP copy from wdsp_static.
int NereusChannelExchange (int channel)
{
	return (int)(_InterlockedAnd (&ch[channel].exchange, 1) != 0);
}

int NereusChannelDownflag (int channel)
{
	return (int)(_InterlockedAnd (&ch[channel].iob.p->slew.downflag, 1) != 0);
}

int NereusChannelExecBypass (int channel)
{
	return (int)(_InterlockedAnd (&ch[channel].iob.p->exec_bypass, 1) != 0);
}

int NereusChannelFlushflag (int channel)
{
	return (int)(_InterlockedAnd (&ch[channel].flushflag, 1) != 0);
}

void NereusChannelClearFlushflag (int channel)
{
	InterlockedBitTestAndReset (&ch[channel].flushflag, 0);
}

int NereusPsNativeQuiescent (int channel)
{
	IOB io = ch[channel].iob.p;
	int quiescent;
	EnterCriticalSection (&ch[channel].csDSP);
	EnterCriticalSection (&ch[channel].csEXCH);
	quiescent = ch[channel].state == 0 &&
		!_InterlockedAnd (&ch[channel].exchange, 1) &&
		!_InterlockedAnd (&ch[channel].flushflag, 1) &&
		!_InterlockedAnd (&io->slew.downflag, 1) &&
		_InterlockedAnd (&io->exec_bypass, 1);
	LeaveCriticalSection (&ch[channel].csEXCH);
	LeaveCriticalSection (&ch[channel].csDSP);
	return quiescent;
}
#endif

void
flushChannel (void* p)
{
	int channel = (int)(uintptr_t)p;
	IOB a = ch[channel].iob.p;
	wdsp_set_thread_name ("Wflush", channel);
	while (!InterlockedAnd(&a->flush_bypass, 0xffffffff))
	{
		WaitForSingleObject(a->Sem_Flush, INFINITE);
		if (!InterlockedAnd(&a->flush_bypass, 0xffffffff))
		{
			EnterCriticalSection(&ch[channel].csDSP);
			EnterCriticalSection(&ch[channel].csEXCH);
			flush_iobuffs(channel);
			InterlockedBitTestAndSet(&a->exec_bypass, 0);
			flush_main(channel);
			LeaveCriticalSection(&ch[channel].csEXCH);
			LeaveCriticalSection(&ch[channel].csDSP);
			InterlockedBitTestAndReset(&ch[channel].flushflag, 0);
			SetEvent (a->Evt_Flushed);
		}
	}
	InterlockedBitTestAndReset(&a->flush_bypass, 0);
	SetEvent (a->Evt_FlushExited);
}

static int end_rebuild (int channel, int oldstate)
{
	if (_InterlockedAnd (&ch[channel].thread_failed, 3))
		return WDSP_ERR_THREAD;
	SetChannelState (channel, oldstate, 0);
	return WDSP_OK;
}

static int threads_failed (int channel)
{
	return _InterlockedAnd (&ch[channel].thread_failed, 3) != 0;
}

PORT
int SetType (int channel, int type)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_type (type)) != WDSP_OK)
		return rc;
	if (type != ch[channel].type || threads_failed (channel))
	{
		int oldstate = SetChannelState (channel, 0, 1);
		pre_main_destroy (channel);
		destroy_main (channel);
		post_main_destroy (channel);
		ch[channel].type = type;
		build_channel (channel);
		return end_rebuild (channel, oldstate);
	}
	return WDSP_OK;
}

PORT
int SetInputBuffsize (int channel, int in_size)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_config (in_size, ch[channel].dsp_size, ch[channel].in_rate, ch[channel].dsp_rate, ch[channel].out_rate)) != WDSP_OK)
		return rc;
	if (in_size != ch[channel].in_size || threads_failed (channel))
	{
		int oldstate = SetChannelState (channel, 0, 1);
		pre_main_destroy (channel);
		post_main_destroy (channel);
		ch[channel].in_size = in_size;
		pre_main_build (channel);
		post_main_build (channel);
		return end_rebuild (channel, oldstate);
	}
	return WDSP_OK;
}

PORT
int SetDSPBuffsize (int channel, int dsp_size)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_config (ch[channel].in_size, dsp_size, ch[channel].in_rate, ch[channel].dsp_rate, ch[channel].out_rate)) != WDSP_OK)
		return rc;
	if (dsp_size != ch[channel].dsp_size || threads_failed (channel))
	{
		int oldstate = SetChannelState (channel, 0, 1);
		pre_main_destroy (channel);
		post_main_destroy (channel);
		ch[channel].dsp_size = dsp_size;
		pre_main_build (channel);
		setDSPBuffsize_main (channel);
		post_main_build (channel);
		return end_rebuild (channel, oldstate);
	}
	return WDSP_OK;
}

PORT
int SetInputSamplerate (int channel, int in_rate)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_config (ch[channel].in_size, ch[channel].dsp_size, in_rate, ch[channel].dsp_rate, ch[channel].out_rate)) != WDSP_OK)
		return rc;
	if (in_rate != ch[channel].in_rate || threads_failed (channel))
	{
		int oldstate = SetChannelState (channel, 0, 1);
		pre_main_destroy (channel);
		post_main_destroy (channel);
		ch[channel].in_rate = in_rate;
		pre_main_build (channel);
		setInputSamplerate_main (channel);
		post_main_build (channel);
		return end_rebuild (channel, oldstate);
	}
	return WDSP_OK;
}

PORT
int SetDSPSamplerate (int channel, int dsp_rate)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_config (ch[channel].in_size, ch[channel].dsp_size, ch[channel].in_rate, dsp_rate, ch[channel].out_rate)) != WDSP_OK)
		return rc;
	if (dsp_rate != ch[channel].dsp_rate || threads_failed (channel))
	{
		int oldstate = SetChannelState (channel, 0, 1);
		pre_main_destroy (channel);
		post_main_destroy (channel);
		ch[channel].dsp_rate = dsp_rate;
		pre_main_build (channel);
		setDSPSamplerate_main (channel);
		post_main_build (channel);
		return end_rebuild (channel, oldstate);
	}
	return WDSP_OK;
}

PORT
int SetOutputSamplerate (int channel, int out_rate)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_config (ch[channel].in_size, ch[channel].dsp_size, ch[channel].in_rate, ch[channel].dsp_rate, out_rate)) != WDSP_OK)
		return rc;
	if (out_rate != ch[channel].out_rate || threads_failed (channel))
	{
		int oldstate = SetChannelState (channel, 0, 1);
		pre_main_destroy (channel);
		post_main_destroy (channel);
		ch[channel].out_rate = out_rate;
		pre_main_build (channel);
		setOutputSamplerate_main (channel);
		post_main_build (channel);
		return end_rebuild (channel, oldstate);
	}
	return WDSP_OK;
}

PORT
int SetAllRates (int channel, int in_rate, int dsp_rate, int out_rate)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_config (ch[channel].in_size, ch[channel].dsp_size, in_rate, dsp_rate, out_rate)) != WDSP_OK)
		return rc;
	if ((in_rate != ch[channel].in_rate) || (dsp_rate != ch[channel].dsp_rate) || (out_rate != ch[channel].out_rate)
		|| threads_failed (channel))
	{
		int oldstate = SetChannelState (channel, 0, 1);
		pre_main_destroy (channel);
		post_main_destroy (channel);
		ch[channel].in_rate  = in_rate;
		ch[channel].dsp_rate = dsp_rate;
		ch[channel].out_rate = out_rate;
		pre_main_build (channel);
		setInputSamplerate_main (channel);
		setDSPSamplerate_main (channel);
		setOutputSamplerate_main (channel);
		post_main_build (channel);
		return end_rebuild (channel, oldstate);
	}
	return WDSP_OK;
}

PORT
int SetChannelSizesAndRates (int channel, int in_size, int dsp_size, int in_rate, int dsp_rate, int out_rate)
{
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_config (in_size, dsp_size, in_rate, dsp_rate, out_rate)) != WDSP_OK)
		return rc;
	if ((in_size != ch[channel].in_size) || (dsp_size != ch[channel].dsp_size) || (in_rate != ch[channel].in_rate)
		|| (dsp_rate != ch[channel].dsp_rate) || (out_rate != ch[channel].out_rate) || threads_failed (channel))
	{
		int new_dsp_size = (dsp_size != ch[channel].dsp_size);
		int new_in_rate  = (in_rate  != ch[channel].in_rate);
		int new_dsp_rate = (dsp_rate != ch[channel].dsp_rate);
		int new_out_rate = (out_rate != ch[channel].out_rate);
		int oldstate = SetChannelState (channel, 0, 1);
		pre_main_destroy (channel);
		post_main_destroy (channel);
		ch[channel].in_size  = in_size;
		ch[channel].dsp_size = dsp_size;
		ch[channel].in_rate  = in_rate;
		ch[channel].dsp_rate = dsp_rate;
		ch[channel].out_rate = out_rate;
		pre_main_build (channel);
		if (new_dsp_size)
			setDSPBuffsize_main (channel);
		if (new_in_rate)
			setInputSamplerate_main (channel);
		if (new_dsp_rate)
			setDSPSamplerate_main (channel);
		if (new_out_rate)
			setOutputSamplerate_main (channel);
		post_main_build (channel);
		return end_rebuild (channel, oldstate);
	}
	return WDSP_OK;
}

// WD5Y 2026.12.21: NereusSDR adapters to TAPR 2.2.0 channel.c check_config
// and SetChannelSizesAndRates (from upstream PR #916). Core validates before
// publishing a wrapper or retiring a live channel.
PORT
int WdspCheckChannelConfig (int channel, int in_size, int dsp_size, int in_rate, int dsp_rate, int out_rate)
{
	if (channel < 0 || channel >= MAX_CHANNELS) return WDSP_ERR_CHANNEL;
	return check_config (in_size, dsp_size, in_rate, dsp_rate, out_rate);
}

// Apply the pair atomically using the channel's current DSP and output geometry.
PORT
int WdspSetInputSizeAndRate (int channel, int in_size, int in_rate)
{
	int rc = check_channel (channel, 1);
	if (rc != WDSP_OK) return rc;
	return SetChannelSizesAndRates (channel, in_size, ch[channel].dsp_size,
		in_rate, ch[channel].dsp_rate, ch[channel].out_rate);
}

// NereusSDR (2026-10-27): drain flag ordering and pending-flush wait.
// Upstream sets downflag and flushflag unlocked; a down-slew that ended
// between them asked for a flush before flushflag was set, and nothing would
// clear it. Flags are raised under csEXCH, and a timed-out drain waits for a
// flush the last fexchange already asked for instead of clobbering flushflag.
PORT
int SetChannelState (int channel, int state, int dmode)
{
	IOB a;
	int prior_state, rc;
	int count = 0;
	const int timeout = 100;
	int was_exchanging = 0;	// NereusSDR (2026-10-27): see the header
	WdspCallerCheck (channel, WDSP_CALLER_SET_CHANNEL_STATE);	// NereusSDR (R-R3-39)
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if (state != 0 && state != 1)
		return WDSP_ERR_PARAM;
	if (state == 1 && _InterlockedAnd (&ch[channel].thread_failed, 3))
		return WDSP_ERR_THREAD;
	a = ch[channel].iob.p;
	prior_state = ch[channel].state;
	if (ch[channel].state != state)
	{
		ch[channel].state = state;
		switch (ch[channel].state)
		{
		case 0:
			// NereusSDR (2026-10-27): see the header. Upstream sets the two
			// flags unlocked (Thetis wdsp/channel.c:271-272 [v2.10.3.15]); a down-slew
			// that ended between them asked for a flush before flushflag was
			// set, and nothing would clear it.
			EnterCriticalSection (&ch[channel].csEXCH);
			was_exchanging = _InterlockedAnd (&ch[channel].exchange, 1);
			InterlockedBitTestAndSet (&a->slew.downflag, 0);
			WdspTestDrainHook (channel);	// NereusSDR test-only seam (dsplock.h); off by default
			InterlockedBitTestAndSet (&ch[channel].flushflag, 0);
			LeaveCriticalSection (&ch[channel].csEXCH);
			if (dmode)
			{
				while (_InterlockedAnd (&ch[channel].flushflag, 1) && count < timeout)
				{
					Sleep(1);
					count++;
				}
			}
			if (count >= timeout)
			{
				// NereusSDR (2026-10-27): see the header. Upstream reset the
				// three flags at once, unlocked (Thetis wdsp/channel.c:281-286
				// [v2.10.3.15]; mi0bot-Thetis the same). A flush is pending
				// exactly when exchange was set as this drain began and is
				// clear now: only the fexchange0/2 call that ends the
				// down-slew clears it during a drain, together with its
				// release of Sem_Flush, under csEXCH (the other writers are
				// this function and channel rebuilds, which the caller runs
				// one at a time with it). flushflag was set, under csEXCH,
				// before any such call could run, and flushChannel clears it
				// once it has run, after it leaves both locks. The wait has
				// no bound: the flush thread lives until CloseChannel and
				// needs only csDSP and csEXCH, each held for one block, so a
				// wait that never ends means the flush thread itself is
				// stuck, which would stall upstream's next drain or teardown
				// as well. WdspWaitDrainFlush reports every 2 s of waiting,
				// as WdspWaitWorkerExit does.
				int flush_pending;
				EnterCriticalSection (&ch[channel].csEXCH);
				flush_pending = was_exchanging && !_InterlockedAnd (&ch[channel].exchange, 1);
				InterlockedBitTestAndReset (&ch[channel].exchange, 0);
				if (!flush_pending)
					InterlockedBitTestAndReset (&ch[channel].flushflag, 0);
				InterlockedBitTestAndReset (&a->slew.downflag, 0);
				LeaveCriticalSection (&ch[channel].csEXCH);
				if (flush_pending)
					WdspWaitDrainFlush (channel);
			}
			break;
		case 1:
			// if a turn-off is still in progress, wait for it to complete before beginning the turn-on
			while (_InterlockedAnd (&ch[channel].flushflag, 1) && count < timeout)
			{
				Sleep(1);
				count++;
			}
			if (count >= timeout)
			{
				InterlockedBitTestAndReset (&ch[channel].exchange, 0);
				InterlockedBitTestAndReset (&ch[channel].flushflag, 0);
				InterlockedBitTestAndReset (&a->slew.downflag, 0);
			}
			InterlockedBitTestAndSet (&a->slew.upflag, 0);
			InterlockedBitTestAndSet (&ch[channel].iob.ch_upslew, 0);
			InterlockedBitTestAndReset (&a->exec_bypass, 0);
			InterlockedBitTestAndSet (&ch[channel].exchange, 0);
			break;
		}
	}
	else if (state == 0 && dmode)
	{	// already OFF; if a turn-off begun with dmode == 0 is still in progress, wait for it to complete
		while (_InterlockedAnd (&ch[channel].flushflag, 1) && count < timeout)
		{
			Sleep(1);
			count++;
		}
		if (count >= timeout)
		{
			InterlockedBitTestAndReset (&ch[channel].exchange, 0);
			InterlockedBitTestAndReset (&ch[channel].flushflag, 0);
			InterlockedBitTestAndReset (&a->slew.downflag, 0);
		}
	}
	return prior_state;
}

PORT
int SetChannelTDelayUp (int channel, double time)
{
	IOB a;
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_time (time)) != WDSP_OK)
		return rc;
	EnterCriticalSection (&ch[channel].csEXCH);
	a = ch[channel].iob.p;
	ch[channel].tdelayup = time;
	update_slews (a);
	LeaveCriticalSection (&ch[channel].csEXCH);
	return WDSP_OK;
}

PORT
int SetChannelTSlewUp (int channel, double time)
{
	IOB a;
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_time (time)) != WDSP_OK)
		return rc;
	EnterCriticalSection (&ch[channel].csEXCH);
	a = ch[channel].iob.p;
	ch[channel].tslewup = time;
	update_slews (a);
	LeaveCriticalSection (&ch[channel].csEXCH);
	return WDSP_OK;
}

PORT
int SetChannelTDelayDown (int channel, double time)
{
	IOB a;
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_time (time)) != WDSP_OK)
		return rc;
	EnterCriticalSection (&ch[channel].csEXCH);
	a = ch[channel].iob.p;
	ch[channel].tdelaydown = time;
	update_slews (a);
	LeaveCriticalSection (&ch[channel].csEXCH);
	return WDSP_OK;
}

PORT
int SetChannelTSlewDown (int channel, double time)
{
	IOB a;
	int rc;
	if ((rc = check_channel (channel, 1)) != WDSP_OK)
		return rc;
	if ((rc = check_time (time)) != WDSP_OK)
		return rc;
	EnterCriticalSection (&ch[channel].csEXCH);
	a = ch[channel].iob.p;
	ch[channel].tslewdown = time;
	update_slews (a);
	LeaveCriticalSection (&ch[channel].csEXCH);
	return WDSP_OK;
}