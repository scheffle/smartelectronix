/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#pragma once

#include "ASupaPhaserCommon.h"

#include <array>
#include <cmath>
#include <vector>

//------------------------------------------------------------------------
namespace SmartElectronix {

//------------------------------------------------------------------------
template <typename FloatT>
class WavetableFPOsc
{
public:
	WavetableFPOsc () { CreateFracTable (); }
	void reset () { phase = 0; }
	void setRate (FloatT samplerate) { fmagic = (bufferSize / samplerate) * 0x1000; }
	void setFreq (FloatT freq) { tmp = (uint32_t) (freq * fmagic); }
	void setStereo (uint32_t otherphase, FloatT stereo)
	{
		phase = otherphase + (uint32_t) (bufferSize * 0x1000 * stereo * 0.5);
	}

	uint32_t getPhase () const { return phase; };

	FloatT getVal ()
	{
		uint32_t index = (phase >> 12) & 0xfff;

		auto osc = buffer[index] + fractable[phase & 0xfff] * dbuffer[index];
		phase += tmp;
		return osc;
	}

private:
	void CreateFracTable ()
	{
		for (size_t i = 0; i < bufferSize; i++)
		{
			fractable[i] = (FloatT) ((double)i / bufferSize);
			buffer[i] =
			    (FloatT) ((1.0 + std::sin ((double)i / bufferSize * 2.0 * 3.1415926535)) * 0.5);
		}

		for (size_t i = 0; i < bufferSize - 1; i++)
			dbuffer[i] = buffer[i + 1] - buffer[i];

		dbuffer[bufferSize - 1] = buffer[0] - buffer[bufferSize - 1];
	}

	static constexpr const size_t bufferSize = 4096;
	std::array<FloatT, bufferSize> buffer;
	std::array<FloatT, bufferSize> dbuffer;
	std::array<FloatT, bufferSize> fractable;

	FloatT fmagic {(bufferSize / 44100.) * 0x1000};

	uint32_t phase {0};
	uint32_t tmp {0};
};
//------------------------------------------------------------------------
template <typename FloatT, size_t maxStages = 23>
class SupaPhaserAlgo
{
	static constexpr FloatT DIST_FIX {0.8};

public:
	SupaPhaserAlgo (ParameterArray& parameters) : parameters (parameters) {}

	void setupProcess (FloatT sampleRate, uint32_t maxBlockSize)
	{
		this->sampleRate = sampleRate;

		osc1.setRate (sampleRate);
		osc2.setRate (sampleRate);
		setupNoise (maxBlockSize);

		std::fill (y1.begin (), y1.end (), 0.);
		std::fill (y2.begin (), y2.end (), 0.);
		std::fill (in_11.begin (), in_11.end (), 0.);
		std::fill (in_12.begin (), in_12.end (), 0.);

		prevOutR = prevOutL = 0.;
		ENV1 = ENV2 = 0.;

		osc1.reset ();
		osc2.reset ();
		osc2.setStereo (osc1.getPhase (), parameters[SupaPhaserParam::Stereo]);
	}

	using StereoBuffer = std::array<FloatT*, 2>;
	void process (StereoBuffer inputs, StereoBuffer outputs, size_t numSamples)
	{
		FloatT* in1 = inputs[0];
		FloatT* in2 = inputs[1];
		FloatT* out1 = outputs[0];
		FloatT* out2 = outputs[1];

		// some usefull pointers
		FloatT* pNoise = noise.data ();

		// input to phaser
		FloatT inputL, inputR;

		// make it quicker...
		FloatT aL, aR, inL, inR;

		// LFO vars
		FloatT LFO1, LFO2;

		FloatT feed = parameters[SupaPhaserParam::Feed] * 0.99;
		FloatT outtmp =
		    gainMap (parameters[SupaPhaserParam::Gain]) * (FloatT)sqrt (1 - feed * feed);
		FloatT freqtmp1 =
		    (1 - parameters[SupaPhaserParam::Mixture]) *
		    (parameters[SupaPhaserParam::MaxFreq] + parameters[SupaPhaserParam::MinFreq]) * 0.5;
		FloatT freqtmp2 =
		    (parameters[SupaPhaserParam::MaxFreq] - parameters[SupaPhaserParam::MinFreq]) * 0.5 *
		    (1 - parameters[SupaPhaserParam::Mixture]);
		FloatT freq = ScaleFreq (parameters[SupaPhaserParam::Freq], 4,
		                         parameters[SupaPhaserParam::Extend] > 0.5 ? 10. : 2.);

		osc1.setFreq (freq);
		osc2.setFreq (freq);
		osc2.setStereo (osc1.getPhase (), parameters[SupaPhaserParam::Stereo]);

		int32_t nStages = Float2Int (parameters[SupaPhaserParam::nStages], 0, (double)maxStages);
		if (nStages < 3)
			nStages = 3;
		if (nStages > maxStages)
			nStages = maxStages;

		// envelope gen 1
		FloatT ga, ga2;
		if (parameters[SupaPhaserParam::Attack] < 0.0001)
			ga = (FloatT)expf (-1. / (sampleRate * 0.0001));
		else
			ga = (FloatT)expf (
			    -1. / (sampleRate * parameters[SupaPhaserParam::Attack] * 0.4)); // 400Ms Max

		ga2 = 1. - ga;

		// envelope gen 2
		FloatT gr, gr2;
		if (parameters[SupaPhaserParam::Release] < 0.0001)
			gr = (FloatT)expf (-1. / (sampleRate * 0.0001));
		else
			gr = (FloatT)expf (-1. / (sampleRate * parameters[SupaPhaserParam::Release]));

		gr2 = 1 - gr;

		FloatT envtmp2 =
		    parameters[SupaPhaserParam::MaxEnv] * 2.5 - parameters[SupaPhaserParam::MinEnv] * 1.5;
		FloatT envtmp1 = parameters[SupaPhaserParam::MinEnv] * 1.5;

		// distortion
		FloatT distMap = sqrtf (parameters[SupaPhaserParam::Distort]) * 0.95;
		FloatT dist = distMap;
		FloatT k = 2. * 0.99 * distMap / (1. - 0.99 * distMap);
		FloatT k2 = (1. + k) * (1. - DIST_FIX * parameters[SupaPhaserParam::Distort]);

		auto invertIndex = VST3::normalizedToSteps (3, 0, parameters[SupaPhaserParam::Invert]);
		bool invertWet = InvertArray[invertIndex].wet;
		bool invertFeed = InvertArray[invertIndex].feed;

		while (numSamples--)
		{
			inL = (*in1++) + (*pNoise);
			inR = (*in2++) + (*pNoise);
			pNoise++;

			/////////////////////////////////////////////////////////////////////////////////////////
			// LEFT
			/////////////////////////////////////////////////////////////////////////////////////////

			// LFO
			LFO1 = osc1.getVal ();

			// Envelope
			FloatT env1in = std::abs (inL);

			if (ENV1 < env1in)
				ENV1 = ga * (ENV1 - env1in) + env1in;
			else
				ENV1 = gr * (ENV1 - env1in) + env1in;

			FloatT envscale = envtmp1 + envtmp2 * ENV1;
			if (envscale > 1.)
				envscale = 1.;

			// phaser parameter
			aL = -parameters[SupaPhaserParam::Mixture] * envscale - freqtmp1 -
			     (FloatT)LFO1 * freqtmp2;

			// Distortion
			inL *= k2 / (1. + k * env1in);

			inputL =
			    inL + prevOutL * feed; // input to the phaser is a mix of x and the feedback signal

			/////////////////////////////////////////////////////////////////////////////////////////
			// RIGHT
			/////////////////////////////////////////////////////////////////////////////////////////

			// LFO
			LFO2 = osc2.getVal ();

			// Envelope
			FloatT env2in = std::abs (inR);

			if (ENV2 < env2in)
				ENV2 = ga * (ENV2 - env2in) + env2in;
			else
				ENV2 = gr * (ENV2 - env2in) + env2in;

			envscale = envtmp1 + envtmp2 * ENV2;
			if (envscale > 1.)
				envscale = 1.;

			// phaser var
			aR = -parameters[SupaPhaserParam::Mixture] * envscale - freqtmp1 -
			     (FloatT)LFO2 * freqtmp2;

			// Distort
			inR *= k2 / (1. + k * env2in);

			inputR = inR + prevOutR * feed;

			// blah...
			phase2 (y1.data (), in_11.data (), y2.data (), in_12.data (), nStages, inputL, inputR,
			        aL, aR);

			prevOutL = y1[nStages - 1];
			prevOutR = y2[nStages - 1];

			if (invertWet)
			{
				*out1++ =
				    (parameters[SupaPhaserParam::DryWet] * (inL + prevOutL) - prevOutL) * outtmp;
				*out2++ =
				    (parameters[SupaPhaserParam::DryWet] * (inR + prevOutR) - prevOutR) * outtmp;
			}
			else
			{
				*out1++ =
				    (parameters[SupaPhaserParam::DryWet] * (inL - prevOutL) + prevOutL) * outtmp;
				*out2++ =
				    (parameters[SupaPhaserParam::DryWet] * (inR - prevOutR) + prevOutR) * outtmp;
			}

			if (invertFeed)
			{
				prevOutL = -prevOutL;
				prevOutR = -prevOutR;
			}
		}
	}

private:
	void phase2 (FloatT* y1, FloatT* in_11, FloatT* y2, FloatT* in_12, int32_t n, FloatT inputL,
	             FloatT inputR, FloatT aLeft, FloatT aRight) const
	{
		FloatT tmpL = y1[0];
		FloatT tmpR = y2[0];

		y1[0] = aLeft * (inputL - y1[0]) + in_11[0];
		y2[0] = aRight * (inputR - y2[0]) + in_12[0];

		in_11[0] = inputL;
		in_12[0] = inputR;

		FloatT tmp2L;
		FloatT tmp2R;
		int32_t ntimes = (n - 1) / 2;
		int32_t i = 1;

		while (ntimes--)
		{
			tmp2L = y1[i];
			tmp2R = y2[i];

			y1[i] = aLeft * (y1[i - 1] - tmp2L) + tmpL;
			y2[i] = aRight * (y2[i - 1] - tmp2R) + tmpR;

			tmpL = y1[i + 1];
			tmpR = y2[i + 1];

			y1[i + 1] = aLeft * (y1[i] - tmpL) + tmp2L;
			y2[i + 1] = aRight * (y2[i] - tmpR) + tmp2R;

			i += 2;
		}

		if ((n - 1) % 2)
		{
			y1[i] = aLeft * (y1[i - 1] - y1[i]) + tmpL;
			y2[i] = aRight * (y2[i - 1] - y2[i]) + tmpR;
		}
	}

	void setupNoise (uint32_t size)
	{
		if (noise.size () == size)
			return;
		noise.resize (size);
		for (auto& n : noise)
			n = (FloatT) (((double)rand ()) / (RAND_MAX * 1048576.0));
	}

	static FloatT gainMap (FloatT mm)
	{
		FloatT db;
		mm = 100. - mm * 100.;
		if (mm <= 0.)
			db = 10.;
		else if (mm < 48.)
			db = 10. - 5. / 12. * mm;
		else if (mm < 84.)
			db = -10. - 10. / 12. * (mm - 48.);
		else if (mm < 96.)
			db = -40. - 20. / 12. * (mm - 84.);
		else if (mm < 100.)
			db = -60. - 35. * (mm - 96.);
		else
			db = -200.;

		return std::pow (10, (db / 20.));
	};

	inline int32_t Float2Int (FloatT f, FloatT min, FloatT max)
	{
		FloatT retval = min + (max - min) * f;
		return (int32_t)floor (retval + 0.5);
	};

	// nice scaling function. Maps [0..1] to [0..max] in a bad way.
	// bad, like in good :) It's SLOW but great, use wisely.
	inline FloatT ScaleFreq (FloatT in, FloatT param, FloatT max)
	{
		return (FloatT) ((std::exp (in * param) - 1.) / (std::exp (param) - 1.) * max);
	}

	std::array<FloatT, maxStages> y1;
	std::array<FloatT, maxStages> in_11;
	std::array<FloatT, maxStages> y2;
	std::array<FloatT, maxStages> in_12;
	FloatT ENV1 {};
	FloatT ENV2 {};
	FloatT prevOutL {};
	FloatT prevOutR {};
	FloatT sampleRate {};
	std::vector<FloatT> noise;

	WavetableFPOsc<FloatT> osc1, osc2;

	ParameterArray& parameters;
};

using SupaPhaserAlgoFloat = SupaPhaserAlgo<float>;
using SupaPhaserAlgoDouble = SupaPhaserAlgo<double>;

//------------------------------------------------------------------------
} // SmartElectronix
