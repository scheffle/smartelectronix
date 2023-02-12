#pragma once

#include "H2OCommon.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

template <typename FloatT>
struct H2OAlgo
{

	void setupProcess (FloatT sampleRate, uint32_t maxBlockSize)
	{
		samplerate = sampleRate;
		msmooth = e = eLP = 0;
	}

	using StereoBuffer = std::array<FloatT*, 2>;
	void process (StereoBuffer inputs, StereoBuffer outputs, size_t numSamples)
	{
		updateLUT ();
	
		FloatT* in1 = inputs[0];
		FloatT* in2 = inputs[1];
		FloatT* out1 = outputs[0];
		FloatT* out2 = outputs[1];

		constexpr FloatT nLUTf_1 = (FloatT)nLUT - 1.f;

		if (saturate)
		{
			while (numSamples--)
			{
				// preamplify
				FloatT inL = (*in1++) * preamp;
				FloatT inR = (*in2++) * preamp;
				FloatT in;

				// this is just input = max(abs(L),abs(R))
				if (inL > 0.)
				{
					if (inR > 0.)
					{
						if (inL > inR)
							in = inL;
						else
							in = inR;
					}
					else
					{
						if (inL > -inR)
							in = inL;
						else
							in = -inR;
					}
				}
				else
				{
					if (inR > 0.)
					{
						if (-inL > inR)
							in = -inL;
						else
							in = inR;
					}
					else
					{
						if (-inL > -inR)
							in = -inL;
						else
							in = -inR;
					}
				}

				// get the envelope
				if (e < in)
					e = ga * (e - in) + in;
				else
					e = gr * (e - in) + in;

				// lopass
				eLP += 0.001 * (e - eLP);

				// calc the compressor response

				FloatT ntmp = eLP * nLUTf_1;
				int32_t n = int32_t (ntmp);
				FloatT m;

				if (n >= nLUT)
					m = LUT[nLUT - 1];
				else
				{
					FloatT alpha = (FloatT)n - ntmp;
					m = LUT[n] + alpha * dLUT[n];
				}

				// m = multiplier...

				// msmooth += 0.001f*(m - msmooth);

				inL *= m; // smooth;
				inR *= m; // smooth;

				// saturate left
				// signum(x)*(2*abs(x) - x*x), stolen from POD
				if (inL > 0.)
				{
					if (inL > 1.)
						inL = 1.;
					else
						inL = 2. * inL - inL * inL;
				}
				else
				{
					if (inL < -1.)
						inL = -1.;
					else
						inL = 2. * inL + inL * inL;
				}

				if (inR > 0.)
				{
					if (inR > 1.)
						inR = 1.;
					else
						inR = 2. * inR - inR * inR;
				}
				else
				{
					if (inR < -1.)
						inR = -1.;
					else
						inR = 2. * inR + inR * inR;
				}

				// return
				*out1++ = inL;
				*out2++ = inR;
			}
		}
		else
		{
			while (numSamples--) // non saturating
			{
				// preamplify
				FloatT inL = (*in1++) * preamp;
				FloatT inR = (*in2++) * preamp;
				FloatT in;

				if (inL > 0.)
				{
					if (inR > 0.)
					{
						if (inL > inR)
							in = inL;
						else
							in = inR;
					}
					else
					{
						if (inL > -inR)
							in = inL;
						else
							in = -inR;
					}
				}
				else
				{
					if (inR > 0.)
					{
						if (-inL > inR)
							in = -inL;
						else
							in = inR;
					}
					else
					{
						if (-inL > -inR)
							in = -inL;
						else
							in = -inR;
					}
				}

				// get the envelope
				if (e < in)
					e = ga * (e - in) + in;
				else
					e = gr * (e - in) + in;

				// lopass
				eLP += 0.001 * (e - eLP);

				// calc the compressor response

				FloatT ntmp = eLP * nLUTf_1;
				int32_t n = int32_t (ntmp);
				FloatT m;

				if (n >= nLUT)
					m = LUT[nLUT - 1];
				else
				{
					FloatT alpha = (FloatT)n - ntmp;
					m = LUT[n] + alpha * dLUT[n];
				}

				// m = multiplier...

				// msmooth += 0.001f*(m - msmooth);

				inL *= m; // smooth;
				inR *= m; // smooth;

				// saturate left
				// signum(x)*(2*abs(x) - x*x), stolen from POD
				if (inL > 0.)
				{
					if (inL > 1.)
						inL = 1.;
				}
				else
				{
					if (inL < -1.)
						inL = -1.;
				}

				if (inR > 0.)
				{
					if (inR > 1.)
						inR = 1.;
				}
				else
				{
					if (inR < -1.)
						inR = -1.;
				}

				// return
				*out1++ = inL;
				*out2++ = inR;
			}
		}

		if (IS_DENORMAL (e))
			e = 0.;

		if (IS_DENORMAL (eLP))
			eLP = 0.;

		if (IS_DENORMAL (msmooth))
			msmooth = 0.;
	}

	void setSaturate (FloatT s) { saturate = s > 0.5; }
	void setPostamp (FloatT p)
	{
		constexpr FloatT k = -0.95;
		auto old = postamp;
		postamp = p * (1. + k) / (1. + k * p);
		needLutUpdate = old != postamp;
	}
	void setAmount (FloatT a)
	{
		auto old = amount;
		amount = a * 0.995;
		needLutUpdate = old != amount;
	}
	void setPreamp (FloatT p)
	{
		if (p < 0.5)
		{
			constexpr FloatT k = -0.95;
			preamp = p * 2. * (1. + k) / (1. + k * p * 2.);
		}
		else
		{
			preamp = p * 2.;
		}
	}
	void setRelease (FloatT r)
	{
		release = 5. + r * 145.;
		if (release < 1.)
			release = 1.;
		gr = std::exp (-1. / (samplerate * release / 1000.));
	}
	void setAttack (FloatT a)
	{
		attack = 5. + a * 145.;
		if (attack < 1.)
			attack = 1.;
		ga = std::exp (-1. / (samplerate * attack / 1000.));
	}

private:
	inline bool IS_DENORMAL (const FloatT flt)
	{
		return flt != 0 && std::abs (flt) < std::numeric_limits<FloatT>::min ();
	}

	void updateLUT ()
	{
		if (!needLutUpdate)
			return;
		FloatT nLUTf_2 = (FloatT)nLUT - 2.;
		FloatT y, z, zz;
		FloatT k = 2. * amount / (1. - amount);
		for (int32_t i = 0; i < nLUT - 1; i++)
		{
			if (i == 0)
				z = 1. / nLUTf_2;
			else
				z = (FloatT)i / nLUTf_2;
			zz = z * z;
			y = (zz + z * 10.) / (zz + z * 9. + 1.);
			LUT[i] = 0.5 * postamp * (1. + k) * y / (1. + k * y) / z;
		}
		LUT[nLUT - 1] = LUT[nLUT - 2];
		for (int32_t i = 0; i < nLUT - 1; i++)
			dLUT[i] = LUT[i + 1] - LUT[i];
		dLUT[nLUT - 1] = 0.;
		needLutUpdate = false;
	}

	static constexpr uint32_t nLUT = 4000; // more than enough!

	std::array<FloatT, nLUT> LUT;
	std::array<FloatT, nLUT> dLUT;

	FloatT ga {};
	FloatT gr {};
	FloatT e {};
	FloatT eLP {};

	FloatT preamp {};
	FloatT amount {};
	FloatT attack {};
	FloatT release {};
	FloatT postamp {};
	bool saturate {};

	FloatT samplerate;
	FloatT msmooth {};

	bool needLutUpdate {true};
};

using H2OAlgoFloat = H2OAlgo<float>;
using H2OAlgoDouble = H2OAlgo<double>;

//------------------------------------------------------------------------
} // SmartElectronix
