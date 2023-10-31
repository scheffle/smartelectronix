
#pragma once

#include "BouncyCommon.h"

#include <cmath>

//------------------------------------------------------------------------
namespace SmartElectronix {

//------------------------------------------------------------------------
template<typename FloatT>
struct Multitap
{
public:
	inline void process (FloatT* inputs, FloatT* outputs, uint32_t nSamples);
	inline void resume ();

protected:
	inline Multitap (uint32_t initialSize);
	inline ~Multitap ();

	inline void setDelay (uint32_t size);
	inline void setParameters (const std::array<FloatT,32>& _amp, const std::array<FloatT,32>& _delay);

private:
	FloatT* buffer;

	std::array<FloatT,32> amp;
	std::array<uint32_t,32> delay;

	uint32_t buffersize;
	uint32_t index;
	uint32_t mask;
};

//------------------------------------------------------------------------
template<typename FloatT, uint32_t max_delay>
struct Bouncy : public Multitap<FloatT>
{
public:
	inline Bouncy (FloatT samplerate = 44100.)
	: Multitap<FloatT> ((uint32_t)(samplerate * max_delay)), samplerate (samplerate)
	{
		fillRand ();
	};

	inline void setSamplerate (FloatT samplerate) { this->samplerate = samplerate; }

	inline virtual ~Bouncy () {}

	inline void setParameters (FloatT max, FloatT d, FloatT a, FloatT r)
	{
		std::array<FloatT,32> delay; // delay in SAMPLES
		std::array<FloatT,32> amp;

		FloatT delay_shape = std::pow (2., std::abs (d * 2. - 1.) * 6. - 3.);
		FloatT amp_shape = std::pow (2., std::abs (a * 2. - 1.) * 6. - 3.);

		FloatT tmp = 0.;
		int32_t j;

		for (j = 0; j < 32; j++)
		{
			FloatT x = (FloatT)j / 31.;
			delay[j] = tmp;
			tmp += std::pow ((d < 0.5) ? 1. - x : x, delay_shape);
			amp[j] = std::pow ((a < 0.5) ? 1. - x : x, amp_shape) * ((1. - r) + r * random[j]);
		}

		tmp = 1. / tmp * max * samplerate * max_delay;

		for (j = 0; j < 32; j++)
			delay[j] = delay[j] * tmp;

		Multitap<FloatT>::setParameters (amp, delay); // set multi-tap delay :-)
	}

	inline void fillRand ()
	{
		static constexpr FloatT randMaxInverse = (FloatT)1.0 / (FloatT)RAND_MAX;
		for (int32_t i = 0; i < 32; i++)
			random[i] = (FloatT)rand () * randMaxInverse;
	}

private:
	FloatT samplerate;
	FloatT random[32];
};

//------------------------------------------------------------------------
template<typename FloatT, uint32_t num_channels, uint32_t max_delay>
struct BouncyAlgo
{
	static constexpr uint32_t MAX_DELAY = max_delay;

	void setSampleRate (FloatT sampleRate)
	{
		std::for_each (bouncy.begin (), bouncy.end (),
					   [&] (auto& el) { el.setSamplerate (sampleRate); });
	}
	void setParameters (FloatT max, FloatT d, FloatT a, FloatT r)
	{
		std::for_each (bouncy.begin (), bouncy.end (),
					   [&] (auto& el) { el.setParameters (max, d, a, r); });
	}
	void fillRand ()
	{
		std::for_each (bouncy.begin (), bouncy.end (), [&] (auto& el) { el.fillRand (); });
	}
	void reset ()
	{
		std::for_each (bouncy.begin (), bouncy.end (), [&] (auto& el) { el.resume (); });
	}

	using Buffer = std::array<FloatT*, num_channels>;
	void process (const Buffer& inputs, const Buffer& outputs, int32_t numSamples)
	{
		for (auto index = 0u; index < num_channels; ++index)
		{
			bouncy[index].process (inputs[index], outputs[index], numSamples);
		}
	}

	std::array<Bouncy<FloatT, max_delay>, num_channels> bouncy;
};

using BouncyAlgoFloat = BouncyAlgo<float, 2, 20>;
using BouncyAlgoDouble = BouncyAlgo<double, 2, 20>;

//------------------------------------------------------------------------
template<typename FloatT>
Multitap<FloatT>::Multitap (uint32_t initialSize)
{
	buffer = 0;

	buffersize = 0;
	mask = 0;
	index = 0;

	for (int32_t i = 0; i < 32; i++)
	{
		delay[i] = 0;
		amp[i] = 0.;
	}

	setDelay (initialSize >= 1024 ? initialSize : 1024);
}

//------------------------------------------------------------------------
template<typename FloatT>
Multitap<FloatT>::~Multitap ()
{
	if (buffer)
		delete[] buffer;
}

//------------------------------------------------------------------------
template<typename FloatT>
void Multitap<FloatT>::process (FloatT* inputs, FloatT* outputs, uint32_t nSamples)
{
	FloatT out0, out1, out2, out3;

	for (uint32_t j = 0; j < nSamples; j++)
	{
		buffer[index] = inputs[j];

		out0 = out1 = out2 = out3 = 0.;

		for (int32_t i = 0; i < 32; i += 4)
		{
			out0 += buffer[(index - delay[i + 0]) & mask] * amp[i + 0];
			out1 += buffer[(index - delay[i + 1]) & mask] * amp[i + 1];
			out2 += buffer[(index - delay[i + 2]) & mask] * amp[i + 2];
			out3 += buffer[(index - delay[i + 3]) & mask] * amp[i + 3];
		}

		outputs[j] = inputs[j] + (out0 + out1 + out2 + out3) / 4.;

		index++;
		index &= mask;
	}
}

//------------------------------------------------------------------------
template<typename FloatT>
void Multitap<FloatT>::setParameters (const std::array<FloatT,32>& _amp, const std::array<FloatT,32>& _delay)
{
	FloatT maxdelay = 0.;
	maxdelay = *std::max_element (std::begin (_delay), std::end (_delay));

	if ((uint32_t)maxdelay > buffersize)
		setDelay ((uint32_t)maxdelay);

	for (auto i = 0u; i < 32u; i++)
		delay[i] = (uint32_t)_delay[i];
	amp = _amp;
}

//------------------------------------------------------------------------
template<typename FloatT>
void Multitap<FloatT>::setDelay (uint32_t size)
{
	if (size <= buffersize)
		return;

	uint32_t n = 1;
	while (n <= size)
		n <<= 1;

	buffersize = n;
	mask = buffersize - 1;
	index = 0;

	if (buffer)
	{
		delete buffer;
		buffer = 0;
	}

	buffer = new FloatT[buffersize];

	resume ();
}

//------------------------------------------------------------------------
template<typename FloatT>
void Multitap<FloatT>::resume ()
{
	for (uint32_t j = 0; j < buffersize; j++)
		buffer[j] = 0.;

	index = 0;
}

//------------------------------------------------------------------------
} // SmartElectronix
