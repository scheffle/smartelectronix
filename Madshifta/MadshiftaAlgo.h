#pragma once

#include "MadshiftaCommon.h"
#include <cassert>

//------------------------------------------------------------------------
namespace SmartElectronix {

//------------------------------------------------------------------------
template<typename FloatT, size_t kNumChannels = 2>
struct MadshiftaAlgo : Madshifta
{
	MadshiftaAlgo (MadshiftaParameters& parameters) : parameters (parameters)
	{
		inp = 0;
		dp = 1;
		dp = dp - (1 << 12);

		// initialize the crossfading buffer with a raised cosine
		for (auto i = 0u; i < nBuffer; i++)
			fade[i] = 0.5f + 0.5f * std::cos ((((FloatT)i / (FloatT)(nBuffer - 1)) - 0.5f) * 2.0f *
											  3.141592f);
	}

	void setupProcess (FloatT sampleRate, uint32_t maxBlockSize)
	{
		for (auto c = 0u; c < kNumChannels; ++c)
		{
			std::fill (buffer[c].begin (), buffer[c].end (), 0.);
			std::fill (delay[c].begin (), delay[c].end (), 0.);
		}
		std::fill (old1.begin (), old1.end (), 0.);
		std::fill (old2.begin (), old2.end (), 0.);
		std::fill (last.begin (), last.end (), 0.);
	}

	void noteOn (uint8_t pitch)
	{
		auto root = rootKeyScaled (parameters[MadshiftaParam::Root]);
		notecount++;
		if (notecount == 1)
			oldtune = parameters[MadshiftaParam::Tune];
		auto s = (FloatT)(pitch - root) / (FloatT)(TuneMax - TuneMin) + 0.5f;
		parameters[MadshiftaParam::Tune].set (s);
	}

	void noteOff (uint8_t pitch)
	{
		notecount--;
		if (notecount <= 0)
		{
			notecount = 0;
			if (parameters[MadshiftaParam::MMode] < 0.5f)
				parameters[MadshiftaParam::Tune].set (oldtune);
		}
	}

	using Buffer = std::array<FloatT*, kNumChannels>;
	void process (Buffer inputs, Buffer outputs, size_t numSamples)
	{
		updateInternalParameters ();

		FloatT inp[kNumChannels];

		for (auto i = 0u; i < numSamples; ++i)
		{
			for (auto c = 0u; c < kNumChannels; ++c)
				inp[c] = inputs[c][i];
			DoProcess (inp);
			for (auto c = 0u; c < kNumChannels; ++c)
				outputs[c][i] = inp[c] * parameters[MadshiftaParam::OutVol];
		}
	}

private:
	uint32_t n_larger (uint32_t number) const
	{
		uint32_t numb = 1;
		while (numb < number)
			numb = numb << 1;
		return numb;
	}

	// simple approximation
	double powerof2 (double a) const { return std::exp (a * 0.69314718056); }

	void updateInternalParameters ()
	{
		// recalculate tune and finetune values for the algorithm:
		semitones = tuneScaled (parameters[MadshiftaParam::Tune]);
		auto f = powerof2 (semitones / 12.0);
		dp = (uint32_t)std::round (((0.5 - parameters[MadshiftaParam::Fine]) * (f * 0.25) + f) *
								   (FloatT)(1 << 12));
		dp = dp - (1 << 12);
		// calculate delay len
		// logarithmic scale for this control:
		auto value =
			std::round (-500.0 * std::log10 ((1.0 - parameters[MadshiftaParam::DelayLen]) + 0.01)) /
			2000.0;
		// lower boundary:
		if (value < 0.0001f)
			value = 0.0001f;
		displace = (uint32_t)std::round (44100.0f * value) + 1;
		auto newDelay = n_larger (displace);
		if (newDelay != nDelay)
		{
			nDelay = n_larger (displace);
			delay_in = 0;
			// nifty wrap-around:
			delay_out = (delay_in - displace) & (nDelay - 1);
			inp = 0;
			p1 = 0;
			p2 = (nBuffer >> 1) << 12; // p2 starts at center of fade
		}
	}

	FloatT DoFilter (FloatT i, FloatT cutoff, FloatT res, uint8_t ch)
	{
		// this is the filter section, currently a simple LP/HP filter
		// is included, but this could be extended
		FloatT fb;

		fb = res + res / (1.0f - cutoff); // calculate feedback for resonance setting
		assert (!std::isnan (fb));
		old1[ch] = old1[ch] + cutoff * (i - old1[ch] + fb * (old1[ch] - old2[ch]));
		assert (!std::isnan (old1[ch]));
		old2[ch] = old2[ch] + cutoff * (old1[ch] - old2[ch]);
		assert (!std::isnan (old2[ch]));
		if (parameters[MadshiftaParam::FType] < 0.5f)
			return old2[ch]; // return lowpass filtered signal
		return i - old2[ch]; // return highpass filtered signal
	}

	void DoProcess (FloatT* i)
	{
		// This is the processing routine that is called for every sample
		// from process() or processReplacing()
		// In its current implementation, i[0] contains the left channel,
		// i[1] the right channel, but this could be extended to more channels.
		// NOTE: arrays are generally not the fastest way to access memory
		// locations, but they show the structured approach better than direct
		// pointer access. But feel free to change that... :-)

		// The algorithm goes like this:
		// out = filter(pitchshift(input + delay(out)*feedback))*volume

		static constexpr auto p4 = 1e-24f; // the threshold for denormalisation on Pentium 4 CPUs

		FloatT a, b;
		uint32_t ul1, ul2;
		uint8_t ch;

		// increasing the delay buffer pointers, including
		// some more power-of-2 automatic wrap arounds
		delay_in = (delay_in + 1) & (nDelay - 1);
		delay_out = (delay_out + 1) & (nDelay - 1);

		ul1 = p1 >> 12; // the '12' is to keep the accuracy...
		ul2 = p2 >> 12;

		for (ch = 0; ch < kNumChannels; ch++) // currently this is intended for 2 channels!
		{
			// write last value at delay_in in delay buffer + denormal fix
			delay[ch][delay_in] = last[ch] + p4;

			// store input value in buffer + feedback of delay buffer at delay_out
			buffer[ch][inp] =
				i[ch] + parameters[MadshiftaParam::DelayFB] * delay[ch][delay_out] + p4;

			// apply the fading to smooth things
			a = buffer[ch][(inp - ul1) & (nBuffer - 1)] * fade[ul1 & (nBuffer - 1)];
			b = buffer[ch][(inp - ul2) & (nBuffer - 1)] * fade[ul2 & (nBuffer - 1)];

			// apply filter & denormal fix
			last[ch] = DoFilter (a + b, parameters[MadshiftaParam::Cutoff],
								 parameters[MadshiftaParam::Resonance], ch) +
					   p4;

			a = parameters[MadshiftaParam::DryWet] * last[ch];

			// do hard clipping, could be improved by saturation shaping:
			if (a > 1.0f)
				a = 1.0f;
			else if (a < -1.0f)
				a = -1.0f;

			// mix processed/unprocessed signal
			i[ch] = i[ch] * (1.0f - parameters[MadshiftaParam::DryWet]) + a + p4;
		}
		p1 = p1 - dp;
		p2 = p2 - dp;

		// increase/wrap input pointer
		inp = (inp + 1) & (nBuffer - 1);
	}

private:
	static constexpr int32_t kFadeSize = 100001;
	static constexpr int32_t kBufferSize = 65537;

	MadshiftaParameters& parameters;

	std::array<FloatT, kFadeSize> fade;
	std::array<std::array<FloatT, kBufferSize>, kNumChannels> delay;
	std::array<std::array<FloatT, kBufferSize>, kNumChannels> buffer;

	std::array<FloatT, kNumChannels> last;
	std::array<FloatT, kNumChannels> old1;
	std::array<FloatT, kNumChannels> old2;

	int32_t semitones; // semitone shift (can be negative)
	FloatT oldtune {}; // last valid MIDI tuning
	uint32_t p1 {};
	uint32_t p2 {}; // output pointers
	uint32_t delay_in {};
	uint32_t delay_out {}; // delay buffer pointers
	uint32_t inp {};	   // input pointer for the shift-buffer
	uint32_t dp {};		   // pointer increment
	uint32_t nSize {10u};  // determine size of fade buffer
	uint32_t nBuffer {1u << nSize};
	uint32_t displace {};
	uint32_t nDelay {};

	int32_t notecount {}; // number of notes currently held down
};

using MadshiftaAlgoFloat = MadshiftaAlgo<float>;
using MadshiftaAlgoDouble = MadshiftaAlgo<double>;

//------------------------------------------------------------------------
} // SmartElectronix
