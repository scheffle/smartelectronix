
#pragma once

#include "CrazyIvanCommon.h"

#include <cmath>

//------------------------------------------------------------------------
namespace SmartElectronix {

//------------------------------------------------------------------------
template <typename FloatT>
struct COnePoleLP
{
	SMTG_ALWAYS_INLINE FloatT GetVal (FloatT in)
	{
		Value += lambda * (in - Value);

		if (std::abs (Value) < 1e-10)
			Value = 0.f;

		if (std::abs (Value) > 1e10)
			Value = 0.f;

		return Value;
	}

	void SetParams (FloatT lambda) { this->lambda = lambda; }
	void suspend () { Value = 0.; }

private:
	FloatT Value {0.}, lambda {0.5};
};

//------------------------------------------------------------------------
template <typename FloatT>
struct CMovingDelay
{
	CMovingDelay () { suspend (); }

	SMTG_ALWAYS_INLINE FloatT GetVal (FloatT in, FloatT delay)
	{
		buffer[index] = in;

		FloatT pointer = (FloatT)index + delay;
		size_t outindex = (size_t)pointer;
		FloatT alpha = pointer - outindex;

		if (outindex >= buffer.size ())
			outindex -= buffer.size ();

		size_t outindex1 = outindex + 1;
		if (outindex1 >= buffer.size ())
			outindex1 -= buffer.size ();

		index--;
		if (index >= buffer.size ())
			index = buffer.size () - 1;

		return (1. - alpha) * buffer[outindex] + alpha * buffer[outindex1];
	};

	void suspend () { std::fill (buffer.begin (), buffer.end (), 0.); };

private:
	std::array<FloatT, 1000000> buffer;
	size_t index {buffer.size () - 1};
};

//------------------------------------------------------------------------
template <typename FloatT>
class CTriOsc
{
public:
	void setSampleRate (FloatT sr) { SampleRateF = sr; }

	SMTG_ALWAYS_INLINE void SetParams (FloatT inMin, FloatT inMax)
	{
		if (inMax > inMin)
		{
			max = inMax;
			min = inMin;
		}
		else
		{
			max = inMin;
			min = inMax;
		}
	}

	SMTG_ALWAYS_INLINE FloatT GetVal (FloatT freq)
	{
		sample += slope * std::abs (freq) / SampleRateF;

		if (sample > 1.f)
		{
			slope = -slope;
			sample = 2.f - sample;
		}

		if (sample < 0.f)
		{
			slope = -slope;
			sample = -sample;
		}

		if (std::abs (sample) < 1e-10)
			sample = 0.;
		if (std::abs (sample) > 1e10)
			sample = 0.;

		return min + sample * (max - min);
	}

	void suspend () { sample = 0.; };

private:
	FloatT sample {0.}, slope {1.}, min {-1}, max {1};
	FloatT SampleRateF {44100.};
};

//------------------------------------------------------------------------
template <typename FloatT>
struct CFlanger
{
	void setSampleRate (FloatT sr) { T.setSampleRate (sr); }

	SMTG_ALWAYS_INLINE void SetParams (FloatT inFreq, FloatT inFeed, FloatT inDry, FloatT inDist,
	                                   FloatT inMindelay, FloatT inMaxdelay)
	{
		T.SetParams (inMindelay, inMaxdelay);

		freq = inFreq;
		f = inFeed;
		freq = inFreq;
		dry = inDry;
		dist = inDist;
		maxdelay = inMaxdelay;
		mindelay = inMindelay;

		if (inDist <= 1)
			tmp2 = 1. + inDist;
		else
			tmp2 = 2. * std::sqrt (inDist);
	}

	SMTG_ALWAYS_INLINE FloatT GetVal (FloatT in)
	{
		FloatT a = in * tmp2 / (1 + dist * in * in);

		FloatT tmp = a + f * (out - a);
		out = tmp - dry * (D.GetVal (tmp, T.GetVal (freq)) + tmp);

		if (fabs (out) < 1e-10)
			out = 0.f;

		if (fabs (out) > 1e10)
			out = 0.f;

		return out;
	}

	void suspend ()
	{
		D.suspend ();
		out = 0.f;
	}

private:
	FloatT f {0.85}, freq {0.5}, dry {0.5}, dist {1.}, maxdelay {100.}, mindelay {0.}, out {0.},
	    tmp2 {2.};
	CMovingDelay<FloatT> D;
	CTriOsc<FloatT> T;
};

//------------------------------------------------------------------------
template <typename FloatT>
struct EnvFollower
{
	EnvFollower () { SetParams (50., 50.); }

	void setSampleRate (FloatT sr) { SampleRateF = sr; }
	void suspend () { env = 0.f; }

	// should be in [0..200]
	void SetParams (FloatT attack, FloatT release)
	{
		if (attack < 0.1)
			attack = 0.1;
		if (release < 0.1)
			release = 0.1;

		a = 1.f - std::pow (10, std::log10 (0.001) / (attack * 0.001 * SampleRateF));
		r = 1.f - std::pow (10, std::log10 (0.001) / (release * 0.001 * SampleRateF));
	}

	inline FloatT GetVal (FloatT in)
	{
		FloatT tmp = std::abs (in);

		if (tmp > env)
			env += a * (tmp - env);
		else
			env += r * (tmp - env);

		return env;
	}

private:
	FloatT a {0.}, r {0.}, env {0.};
	FloatT SampleRateF {44100.};
};

//------------------------------------------------------------------------
template <typename FloatT>
struct CrazyIvanAlgo
{
	using COnePoleLP = COnePoleLP<FloatT>;
	using CMovingDelay = CMovingDelay<FloatT>;
	using CTriOsc = CTriOsc<FloatT>;
	using CFlanger = CFlanger<FloatT>;
	using EnvFollower = EnvFollower<FloatT>;

	CrazyIvanAlgo (CrazyIvanParameters& parameters) : parameters (parameters) {}

	void setupProcess (FloatT inSampleRate, uint32_t maxBlockSize)
	{
		S.setSampleRate (inSampleRate);
		S2.setSampleRate (inSampleRate);
		F.setSampleRate (inSampleRate);
		E.setSampleRate (inSampleRate);
		LP.suspend ();
		Delay.suspend ();
		S.suspend ();
		S2.suspend ();
		F.suspend ();
		E.suspend ();
		ivan_output = 0.;
		sampleRate = inSampleRate;
	}

	void setDirty () { dirty = true; }

	using StereoBuffer = std::array<FloatT*, 2>;
	void process (StereoBuffer inputs, StereoBuffer outputs, size_t numSamples)
	{
		if (dirty)
		{
			LP.SetParams (1. - parameters[CrazyIvanParam::Damp]);

			FloatT freq1 = parameters[CrazyIvanParam::Freq1];

			FloatT x1 = std::abs (freq1 - freq1 * parameters[CrazyIvanParam::Dfreq1]);
			FloatT x2 = std::abs (freq1 + freq1 * parameters[CrazyIvanParam::Dfreq1]);

			if (x1 < 0.01)
				x1 = 0.01;
			if (x2 < 0.01)
				x2 = 0.01;

			x1 = sampleRate / x1;
			if (x1 > 500000.)
				x1 = 500000.;
			x2 = sampleRate / x2;
			if (x2 > 500000.)
				x2 = 500000.;

			S.SetParams (x1, x2);
			F.SetParams (parameters[CrazyIvanParam::Freq2], parameters[CrazyIvanParam::Feed2],
			             parameters[CrazyIvanParam::Drywet], parameters[CrazyIvanParam::Dist],
			             parameters[CrazyIvanParam::Mindelay],
			             parameters[CrazyIvanParam::Maxdelay]);

			E.SetParams (parameters[CrazyIvanParam::Attack], parameters[CrazyIvanParam::Release]);

			dirty = false;
		}
		FloatT* out1 = outputs[0];
		FloatT* out2 = outputs[1];
		FloatT* in1 = inputs[0];
		bool murder = parameters[CrazyIvanParam::Murder] > 0.5;
		short mask = (short)parameters[CrazyIvanParam::Bits];
		bool b_and = parameters[CrazyIvanParam::And] > 0.5;
		bool b_xor = parameters[CrazyIvanParam::Xor] > 0.5;
		bool power = parameters[CrazyIvanParam::Power] > 0.5;
		FloatT tmp1 = (1.f - parameters[CrazyIvanParam::Drywet]);
		FloatT tmp2 = parameters[CrazyIvanParam::Drywet] * parameters[CrazyIvanParam::Amp];
		FloatT tmp4 = (1.f - parameters[CrazyIvanParam::Feed1]);
		FloatT tmp3 = parameters[CrazyIvanParam::Limiter] * 0.5;

		for (size_t i = 0; i < numSamples; ++i)
		{
			FloatT bitout;

			if (murder)
				bitout = process1 (in1[i], mask, b_xor, b_and, power);
			else
				bitout = in1[i];

			ivan_output = F.GetVal (Delay.GetVal (
			    LP.GetVal (parameters[CrazyIvanParam::Feed1] * ivan_output + tmp4 * bitout),
			    S.GetVal (TriToSine (S2.GetVal (parameters[CrazyIvanParam::Vibfreq])) *
			              parameters[CrazyIvanParam::Dvibfreq])));

			FloatT env_out = E.GetVal (ivan_output);

			if (env_out < 1.)
				ivan_output *= 1. - tmp3 * env_out;
			else
				ivan_output *= (1. - tmp3 * 2.) + tmp3 / env_out;

			out1[i] = in1[i] * tmp1 + ivan_output * tmp2;
			out2[i] = in1[i] * tmp1 + ivan_output * tmp2;
		}

		if (std::abs (ivan_output) < 1e-10 || std::abs (ivan_output) > 1e10)
			ivan_output = 0.;
	}

private:
	SMTG_ALWAYS_INLINE FloatT clip (FloatT x) const
	{
		if (x > 1.)
			x = 1.;
		else
		{
			if (x < -1.)
				x = -1.;
		}

		return x;
	}

	SMTG_ALWAYS_INLINE FloatT TriToSine (FloatT Value) const
	{
		FloatT v2 = Value * Value;
		return Value * (1.569799213f + 0.5f * (-1.279196852f + 0.139598426f * v2) * v2);
	};

	SMTG_ALWAYS_INLINE FloatT process1 (FloatT in, short mask, bool b_xor, bool b_and,
	                                    bool power) const
	{
		bool sign = in < 0.;

		in = clip (std::abs (in));

		if (power)
			in = std::pow (in, 1. / 3.);

		short x = (short)(in * 32767.);

		if (b_xor)
			x = x ^ mask;

		if (b_and)
			x = x & mask;

		x &= 0x7fff; // reset the sign bit

		FloatT out = (FloatT)x / 32767.;

		if (power)
			out = std::pow (out, 3.);

		return sign ? -out : out;
	}

	COnePoleLP LP;
	CMovingDelay Delay;
	CTriOsc S, S2;
	CFlanger F;
	EnvFollower E;

	FloatT ivan_output {0.};
	FloatT sampleRate {44100.};

	bool dirty {true};

	CrazyIvanParameters& parameters;
};

using CrazyIvanAlgoFloat = CrazyIvanAlgo<float>;
using CrazyIvanAlgoDouble = CrazyIvanAlgo<double>;

//------------------------------------------------------------------------
} // SmartElectronix
