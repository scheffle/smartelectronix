#pragma once

#include "CyanideCommon.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

//------------------------------------------------------------------------
template<typename FloatT>
inline bool IS_DENORMAL (FloatT x)
{
	return std::abs (x) < 0.000001;
}

//------------------------------------------------------------------------
template<typename FloatT>
struct XOverCoeffs
{
	FloatT aA1 {};
	FloatT aA2 {};
	FloatT bA2 {};
};

//------------------------------------------------------------------------
template<typename FloatT, size_t nPre>
class ButterXOver
{
public:
	ButterXOver ()
	{
		precompute ();
		settype (0.);
	}

	SMTG_ALWAYS_INLINE void process (FloatT* input, FloatT* output, int32_t filter, int32_t nSamp)
	{
		int32_t realfreq = freq >> 2;

		if (realfreq == filter)
		{
			process (input, output, nSamp);
			return;
		}

		FloatT outA2;
		int32_t add = filter > realfreq ? 1 : -1;

		for (int32_t i = 0; i < nSamp; i++)
		{
			outA2 = Pre[realfreq].aA2 * (input[i] - out_2_A2);
			outA1 = Pre[realfreq].aA1 * (input[i] - outA1) + in_1;
			outA2 += Pre[realfreq].bA2 * (in_1 - out_1_A2) + in_2;

			out_2_A2 = out_1_A2;
			out_1_A2 = outA2;
			in_2 = in_1;
			in_1 = input[i];

			output[i] = m2 * outA2 + m1 * outA1; // mix = [-1..1]

			if (realfreq != filter)
			{
				freq += add;
				realfreq = freq >> 2;
			}
		}
	}

	void precompute ()
	{
		double freq = 100.0;
		double mfreq;

		if (samplerate <= 44101.)
			mfreq = std::pow (((samplerate * 0.5 - 10.) / 100.0), (1.00 / (double)nPre));
		else
			mfreq = std::pow (((44100. * 0.5 - 10.) / 100.0), (1.00 / (double)nPre));

		long double Wd, tmp, tmp2;
		int32_t i;
		for (i = 0; i < nPre - 1; i++)
		{
			Wd = (2.0 * 3.141592653 * freq) / samplerate;

			tmp = std::tan (Wd * 0.5);
			tmp2 = 1.0 / (1.0 + tmp + tmp * tmp);

			Pre[i].aA1 = (FloatT)((-1.0 + tmp) / (1.0 + tmp));
			Pre[i].aA2 = (FloatT)((1 - tmp + tmp * tmp) * tmp2);
			Pre[i].bA2 = (FloatT)((2.0 * tmp * tmp - 2.0) * tmp2);

			PreFreq[i] = (FloatT)freq;

			freq *= mfreq;
		}

		Wd = (2.0 * 3.141592653 * (samplerate * 0.5 - 10.)) / samplerate;

		tmp = std::tan (Wd * 0.5);
		tmp2 = 1.0 + tmp + tmp * tmp;

		Pre[i].aA1 = (FloatT)((-1.0 + tmp) / (1.0 + tmp));
		Pre[i].aA2 = (FloatT)((1 - tmp + tmp * tmp) / tmp2);
		Pre[i].bA2 = (FloatT)((2.0 * tmp * tmp - 2.0) / tmp2);

		PreFreq[i] = (FloatT)freq;
	}
	void denormalise ()
	{
		if (IS_DENORMAL (outA1))
			outA1 = 0.f;
		if (IS_DENORMAL (out_2_A2))
			out_2_A2 = 0.f;
		if (IS_DENORMAL (out_1_A2))
			out_1_A2 = 0.f;
	}
	void suspend () { in_2 = outA1 = in_1 = out_2_A2 = out_1_A2 = 0.; }
	void setrate (FloatT sr)
	{
		if (samplerate != sr)
		{
			samplerate = sr;
			precompute ();
			suspend ();
		}
	}
	void settype (FloatT t)
	{
		constexpr FloatT amt = 4.;
		constexpr FloatT tmp = 0.5 * amt;
		t = 0.5 * std::tanh (amt * t - tmp) / std::tanh (tmp) + 0.5; // some empirical ch00ning
		FloatT a = (FloatT)std::cos (t * 3.141592 * 0.5) * 0.7;
		FloatT b = (FloatT)std::sin (t * 3.141592 * 0.5) * 0.7;
		m2 = (a - b) * 0.5;
		m1 = (a + b) * 0.5;
	}

	static double calcFreq (double norm, double sampleRate)
	{
		double freq = 100.0;
		double mfreq;

		if (sampleRate <= 44101.)
			mfreq = std::pow (((sampleRate * 0.5 - 10.) / 100.0), (1.00 / (double)nPre));
		else
			mfreq = std::pow (((44100. * 0.5 - 10.) / 100.0), (1.00 / (double)nPre));

		auto index = static_cast<size_t> (norm * (nPre - 1));
		for (auto i = 0; i < index; ++i)
			freq *= mfreq;
		return freq;
	}

private:
	SMTG_ALWAYS_INLINE void process (FloatT* input, FloatT* output, int32_t nSamp)
	{
		uint32_t realfreq = freq >> 2;

		for (int32_t i = 0; i < nSamp; i++)
		{
			auto outA2 = Pre[realfreq].aA2 * (input[i] - out_2_A2);

			outA1 = Pre[realfreq].aA1 * (input[i] - outA1) + in_1;

			outA2 += Pre[realfreq].bA2 * (in_1 - out_1_A2) + in_2;

			out_2_A2 = out_1_A2;
			out_1_A2 = outA2;
			in_2 = in_1;
			in_1 = input[i];

			output[i] = m2 * outA2 + m1 * outA1; // mix = [-1..1]
		}
	}

	FloatT outA1 {}, in_1 {}, out_2_A2 {}, out_1_A2 {}, m1 {}, m2 {}, in_2 {};
	FloatT samplerate {44100.};
	int32_t freq {(nPre - 1) << 2};

	std::array<XOverCoeffs<FloatT>, nPre> Pre;
	std::array<FloatT, nPre> PreFreq;
};

template<typename FloatT>
class Polyphase
{
public:
	Polyphase () { suspend (); }

	SMTG_ALWAYS_INLINE void Downsample (FloatT* input, FloatT* output, int32_t nSamples)
	{
		int32_t index = 0;
		for (int32_t i = 0; i < nSamples; i++, index += 2)
		{
			uout[0] = (input[index] - uout[0]) * 0.1473771136010466 + uin_1[0];
			lout[0] = (input[index + 1] - lout[0]) * 0.039151597734460045 + lin_1[0];

			lin_1[0] = input[index + 1];
			uin_1[0] = input[index];

			uout[1] = (uout[0] - uout[1]) * 0.48246854276970014 + uin_1[1];
			lout[1] = (lout[0] - lout[1]) * 0.3026468483284934 + lin_1[1];

			lin_1[1] = lout[0];
			uin_1[1] = uout[0];

			uout[2] = (uout[1] - uout[2]) * 0.8830050257693731 + uin_1[2];
			lout[2] = (lout[1] - lout[2]) * 0.6746159185469639 + lin_1[2];

			lin_1[2] = lout[1];
			uin_1[2] = uout[1];

			output[i] = (lout[2] + uout[2]) * 0.5;
		}
	}

	SMTG_ALWAYS_INLINE void Upsample (FloatT* input, FloatT* output, int32_t nSamples)
	{
		int32_t index = 0;
		for (int32_t i = 0; i < nSamples; i++)
		{
			lout[0] = (input[i] - lout[0]) * 0.039151597734460045 + lin_1[0];
			uout[0] = (input[i] - uout[0]) * 0.147377113601046600 + uin_1[0];

			uin_1[0] = lin_1[0] = input[i];

			uout[1] = (uout[0] - uout[1]) * 0.48246854276970014 + uin_1[1];
			lout[1] = (lout[0] - lout[1]) * 0.30264684832849340 + lin_1[1];

			lin_1[1] = lout[0];
			uin_1[1] = uout[0];

			output[index] = lout[2] = (lout[1] - lout[2]) * 0.6746159185469639 + lin_1[2];
			output[index + 1] = uout[2] = (uout[1] - uout[2]) * 0.8830050257693731 + uin_1[2];

			uin_1[2] = uout[1];
			lin_1[2] = lout[1];

			index += 2;
		}
	}
	void suspend ()
	{
		lout[0] = lout[1] = lout[2] = 0.;
		uout[0] = uout[1] = uout[2] = 0.;

		uin_1[0] = uin_1[1] = uin_1[2] = 0.;
		lin_1[0] = lin_1[1] = lin_1[2] = 0.;
	}
	void denormalise ()
	{
		if (IS_DENORMAL (lout[0]))
			lout[0] = 0.;
		if (IS_DENORMAL (lout[1]))
			lout[1] = 0.;
		if (IS_DENORMAL (lout[2]))
			lout[2] = 0.;

		if (IS_DENORMAL (uout[0]))
			uout[0] = 0.;
		if (IS_DENORMAL (uout[1]))
			uout[1] = 0.;
		if (IS_DENORMAL (uout[2]))
			uout[2] = 0.;
	}

private:
	FloatT uout[3];
	FloatT uin_1[3];

	FloatT lout[3];
	FloatT lin_1[3];
};

template<typename FloatT>
struct KnoopVector
{
	uint32_t I;
	FloatT i;
};

// Bezier
template<typename FloatT, typename CancelProc>
inline SplinePoint<FloatT> RecursiveSpline (const SplinePoint<FloatT>* data, int32_t i, int32_t j,
											FloatT t, CancelProc canceled)
{
	if (j == 1)
	{
		SplinePoint<FloatT> a;

		a.x = data[i].x + t * (data[i + 1].x - data[i].x);
		a.y = data[i].y + t * (data[i + 1].y - data[i].y);

		return a;
	}
	auto a = RecursiveSpline (data, i, j - 1, t, canceled);
	if (canceled ())
		return {};
	auto b = RecursiveSpline (data, i + 1, j - 1, t, canceled);

	a.x += t * (b.x - a.x);
	a.y += t * (b.y - a.y);

	return a;
}

// B-Splines

template<typename FloatT>
FloatT blend4 (int32_t i, FloatT u)
{
	FloatT tmp = u - (FloatT)i;

	if (u < i || u > i + 4)
		return 0.;

	if (u <= i + 1)
	{
		return tmp * tmp * tmp * 0.1666667;
	}
	if (u <= i + 2)
	{
		return 0.66667 + ((2. - 0.5 * tmp) * tmp - 2.) * tmp;
	}
	if (u <= i + 3)
	{
		return -7.3333 + (10. + (0.5 * tmp - 4.) * tmp) * tmp;
	}
	if (u <= i + 4)
	{
		return 10.66667 + ((2. - 0.166667 * tmp) * tmp - 8.) * tmp;
	}
	return 0.;
}

template<typename FloatT>
void getpoint (SplinePoint<FloatT>& P, SplinePoint<FloatT>* Control, int32_t n, FloatT u)
{
	FloatT tmp;

	P.x = 0.f;
	P.y = 0.f;

	for (int32_t i = 0; i < n; i++)
	{
		tmp = blend4 (i, u);
		P.x += Control[i].x * tmp;
		P.y += Control[i].y * tmp;
	}
}

template<size_t num_output, typename FloatT, typename CancelProc>
std::array<SplinePoint<FloatT>, num_output> bspline (int32_t n, int32_t t,
													 SplinePoint<FloatT>* control,
													 CancelProc canceled)
{
	/*********************************************************************

	Parameters:
		n          - the number of control points minus 1
		t          - the degree of the polynomial plus 1
		control    - control SplinePoint array made up of SplinePoint stucture
		output     - array in which the calculate spline points are to be put
		num_output - how many points on the spline are to be calculated

	Pre-conditions:
		n+2>t  (no curve results if n+2<=t)
		control array contains the number of points specified by n
		output array is the proper size to hold num_output SplinePoint structures

	**********************************************************************/
	std::array<SplinePoint<FloatT>, num_output> output;
	{
		KnoopVector<FloatT>* u;
		SplinePoint<FloatT> calcxyz;
		int32_t output_index;

		u = new KnoopVector<FloatT>[n + t + 1];
		compute_intervals (u, n, t);

		FloatT increment =
			(FloatT)(n - t + 2) / (num_output - 1); // how much parameter goes up each time
		FloatT interval = 0;

		for (output_index = 0; output_index < num_output - 1 && !canceled (); output_index++)
		{
			compute_point (u, n, t, interval, control, &calcxyz);

			output[output_index].x = calcxyz.x;
			output[output_index].y = calcxyz.y;

			interval += increment; // increment our parameter
		}

		output[num_output - 1].x = control[n].x; // put in the last SplinePoint
		output[num_output - 1].y = control[n].y;

		delete u;
	}
	return output;
}

template<typename FloatT>
void compute_intervals (KnoopVector<FloatT>* u, int32_t n, int32_t t)
{
	for (int32_t j = 0; j <= n + t; j++)
	{
		if (j < t)
		{
			u[j].I = 0;
			u[j].i = (FloatT)u[j].I;
		}
		else if ((t <= j) && (j <= n))
		{
			u[j].I = j - t + 1;
			u[j].i = (FloatT)u[j].I;
		}
		else
		{
			if (j > n)
			{
				u[j].I = n - t + 2; // if n-t=-2 then we're screwed, everything goes to 0
				u[j].i = (FloatT)u[j].I;
			}
		}
	}
}

template<typename FloatT>
FloatT blend1 (int32_t k, int32_t t, const KnoopVector<FloatT>* u, FloatT v)
{
	FloatT value;

	if (t == 1) // base case for the recursion
	{
		if ((u[k].i <= v) && (v < u[k + 1].i))
			value = 1;
		else
			value = 0;
	}
	else
	{
		if ((u[k + t - 1].I == u[k].I) && (u[k + t].I == u[k + 1].I)) // check for divide by zero
		{
			value = 0;
		}
		else
		{
			if (u[k + t - 1].I == u[k].I) // if a term's denominator is zero,use just the other
			{
				value = (u[k + t].i - v) / (u[k + t].i - u[k + 1].i) * blend1 (k + 1, t - 1, u, v);
			}
			else
			{
				if (u[k + t].I == u[k + 1].I)
					value = (v - u[k].i) / (u[k + t - 1].i - u[k].i) * blend1 (k, t - 1, u, v);
				else
					value =
						(v - u[k].i) / (u[k + t - 1].i - u[k].i) * blend1 (k, t - 1, u, v) +
						(u[k + t].i - v) / (u[k + t].i - u[k + 1].i) * blend1 (k + 1, t - 1, u, v);
			}
		}
	}
	return value;
}

template<typename FloatT>
void compute_point (const KnoopVector<FloatT>* u, int32_t n, int32_t t, FloatT v,
					const SplinePoint<FloatT>* control, SplinePoint<FloatT>* output)
{
	FloatT temp;

	// initialize the variables that will hold our outputted SplinePoint
	output->x = 0;
	output->y = 0;

	int32_t index = (int32_t)v;

	for (int32_t k = index; k < index + t; k++) // only add those who are non-zero!!!
	{
		temp = blend1 (k, t, u, v); // same blend is used for each dimension coordinate

		output->x += (control[k]).x * temp;
		output->y += (control[k]).y * temp;
	}
}

//------------------------------------------------------------------------
template<typename FloatT>
class Shaper
{
	static constexpr size_t extra_bits = 8;
	static constexpr size_t table_bits = 10;
	static constexpr size_t table_size = 1 << table_bits;
	static constexpr size_t frac_bits = 16 - table_bits + extra_bits;
	static constexpr size_t frac_size = 1 << frac_bits;
	static constexpr FloatT MAXERROR = 0.000001;

public:
	using SplinePoint = SplinePoint<FloatT>;
	using KnoopVector = KnoopVector<FloatT>;
	using SplinePointTempArray = std::array<SplinePoint, SplinePointDataSet::MaxPoints>;
	using DataArray = std::array<FloatT, table_size + 3>;
	static constexpr int32_t degree = SplinePointDataSet::degree;

	SMTG_ALWAYS_INLINE void process (FloatT* input, FloatT* output, int32_t nSamp)
	{
		auto a = data[table_size + 1];
		auto b = data[table_size + 2];
		auto ab = a - b;

		for (int32_t i = 0; i < nSamp; i++)
		{
			double val = std::abs (input[i]) + (68719476736.0 * 1.5) / (1 << extra_bits);
			uint32_t A = ((uint32_t*)&val)[0];
			uint32_t index = (A >> frac_bits);

			if (index < table_size)
			{
				FloatT frac = (A & (frac_size - 1)) * (1.f / (FloatT)frac_size);

				if (input[i] >= 0.f)
					output[i] = data[index] + frac * (data[index + 1] - data[index]);
				else
					output[i] = -(data[index] + frac * (data[index + 1] - data[index]));
			}
			else
			{
				if (input[i] >= 0.f)
					output[i] = a * input[i] - ab;
				else
					output[i] = a * input[i] + ab;
			}
		}
	}

	DataArray& getData () { return data; }

	template<typename CancelProc>
	static DataArray createData (const SplinePointDataSet& pds, CancelProc canceled)
	{
		DataArray data;

		SplinePointTempArray p2;

		FillP2 (pds, p2);

		if (pds.numPoints >= degree)
		{
			FloatT WantedX = 0.0;
			FloatT dx = 1. / (FloatT)table_size;
			FloatT y;

			KnoopVector* u;
			u = new KnoopVector[pds.numPoints + degree];
			compute_intervals (u, pds.numPoints - 1, degree);

			data[0] = 0.f;
			WantedX += dx;
			for (int32_t i = 1; i < table_size && canceled () == false; i++)
			{
				y = GetBSplinePoint (WantedX, u, pds.numPoints, p2, canceled);
				data[i] = y;
				WantedX += dx;
			}

			delete u;
		}
		else
		{
			FloatT WantedX = 0.;
			FloatT dx = 1. / (FloatT)table_size;
			FloatT y;

			data[0] = 0.;
			WantedX += dx;

			for (int32_t i = 1; i < table_size && canceled () == false; i++)
			{
				y = GetSplinePoint (WantedX, pds.numPoints, p2, canceled);
				data[i] = y;
				WantedX += dx;
			}
		}

		data[table_size] = 2 * data[table_size - 1] - data[table_size - 2];

		// a and b

		FloatT x1 = p2[pds.numPoints - 2].x;
		FloatT y1 = p2[pds.numPoints - 2].y;
		FloatT x2 = p2[pds.numPoints - 1].x;
		FloatT y2 = p2[pds.numPoints - 1].y;

		FloatT temp = x1 - x2;

		FloatT a {}, b {};

		if (temp == 0.)
		{
			if (y2 > y1)
				a = 1.;
			else
				a = -1.;
		}
		else
			a = (y1 - y2) / temp;

		if (a > 2.)
			a = 2.;
		else if (a < -2.)
			a = -2.;

		b = y2;

		data[table_size + 1] = a;
		data[table_size + 2] = b;
		return data;
	}

	static void updatedata (const SplinePointDataSet& pds, DataArray& data)
	{
		data = std::move (createData (pds, [] () { return false; }));
	}

private:
	static void FillP2 (const SplinePointDataSet& pds, SplinePointTempArray& p2)
	{
		for (int32_t i = 0; i < pds.numPoints; i++)
		{
			auto x = pds.points[i].x;
			auto y = 1. - pds.points[i].y;

			p2[i].x = x * x;
			p2[i].y = y * y;
		}
	}

	template<typename CancelProc>
	static FloatT GetSplinePoint (FloatT wantedX, int32_t numPoints, SplinePointTempArray& p2,
								  CancelProc canceled)
	{
		SplinePoint P;

		FloatT minparam = 0.;
		FloatT maxparam = 1.;
		FloatT midparam = (minparam + maxparam) * 0.5;

		FloatT error = 10.;
		int32_t nIter = 0;
		int32_t maxiter = 300;

		while ((error > MAXERROR) && (nIter < maxiter) && !canceled ())
		{
			P = RecursiveSpline (p2.data (), 0, numPoints - 1, midparam, canceled);

			if (P.x <= wantedX)
			{
				minparam = midparam;
				error = wantedX - P.x;
			}
			if (P.x >= wantedX)
			{
				maxparam = midparam;
				error = P.x - wantedX;
			}

			midparam = (minparam + maxparam) * 0.5;

			nIter++;
		}

		return P.y;
	}

	template<typename CancelProc>
	static FloatT GetBSplinePoint (FloatT wantedX, KnoopVector* u, int32_t numPoints,
								   SplinePointTempArray& p2, CancelProc canceled)
	{
		SplinePoint P;

		FloatT minparam = 0.;
		FloatT maxparam = (FloatT)(numPoints - degree + 1.);
		FloatT midparam = (minparam + maxparam) * 0.5;

		FloatT error = 10.;
		int32_t nIter = 0;
		int32_t maxiter = 300;

		while ((error > MAXERROR) && (nIter < maxiter) && !canceled ())
		{
			compute_point (u, numPoints - 1, degree, midparam, p2.data (), &P);

			if (P.x <= wantedX)
			{
				minparam = midparam;
				error = wantedX - P.x;
			}
			if (P.x >= wantedX)
			{
				maxparam = midparam;
				error = P.x - wantedX;
			}

			midparam = (minparam + maxparam) * 0.5;

			nIter++;
		}

		return P.y;
	}

	DataArray data;
};

//------------------------------------------------------------------------
template<typename FloatT>
struct CyanideAlgo
{
	static constexpr size_t nPre = 1024;
	using ButterXOver = ButterXOver<FloatT, nPre>;

	CyanideAlgo (CyanideParameters& parameter) : parameter (parameter)
	{
		for (size_t i = 0; i < FRAME_SIZE; i++)
			noise[i] =
				(FloatT)(((double)rand ()) / (RAND_MAX * 1048576.0)); // anti-denormalising noise
	}
	void setupProcess (FloatT sampleRate, uint32_t maxBlockSize)
	{
		F1L.setrate (sampleRate);
		F1R.setrate (sampleRate);
		F2L.setrate (sampleRate);
		F2R.setrate (sampleRate);

		for (auto& p : P1)
			p.suspend ();
		for (auto& p : P2)
			p.suspend ();
	}

	using StereoBuffer = std::array<FloatT*, 2>;
	void process (StereoBuffer inputs, StereoBuffer outputs, int32_t numSamples)
	{
		FloatT* in1 = inputs[0];
		FloatT* in2 = inputs[1];
		FloatT* out1 = outputs[0];
		FloatT* out2 = outputs[1];

		int32_t newf1 = (int32_t)(parameter[CyanideParam::PreFilter] * (nPre - 1.f));
		int32_t newf2 = (int32_t)(parameter[CyanideParam::PostFilter] * (nPre - 1.f));
		FloatT PreGain = gainMapScaled (parameter[CyanideParam::PreGain]);
		FloatT PostGain = gainMapScaled (parameter[CyanideParam::PostGain]);
		FloatT m1 = std::sin (parameter[CyanideParam::DryWet] * 3.141592f * 0.5f);
		FloatT m2 = std::cos (parameter[CyanideParam::DryWet] * 3.141592f * 0.5f);

		bool oversample = parameter[CyanideParam::OverSample] > 0.5f;

		if (previous_oversample != oversample)
		{
			for (int32_t i = 0; i < 8; i++)
			{
				P1[i].suspend ();
				P2[i].suspend ();
			}

			previous_oversample = oversample;
		}

		F1L.settype (parameter[CyanideParam::PreType]);
		F1R.settype (parameter[CyanideParam::PreType]);
		F2L.settype (parameter[CyanideParam::PostType]);
		F2R.settype (parameter[CyanideParam::PostType]);

		// left

		amp (in1, buffer1.data (), noise.data (), PreGain, numSamples);
		F1L.process (buffer1.data (), buffer1.data (), newf1, numSamples);

		if (!oversample)
			shaper.process (buffer1.data (), buffer1.data (), numSamples);
		else
		{
			P1[0].Upsample (buffer1.data (), buffer2.data (), numSamples);
			P1[1].Upsample (buffer2.data (), buffer1.data (), numSamples * 2);
			P1[2].Upsample (buffer1.data (), buffer2.data (), numSamples * 4);
			P1[3].Upsample (buffer2.data (), buffer1.data (), numSamples * 8);

			shaper.process (buffer1.data (), buffer1.data (), numSamples * 16);

			P1[4].Downsample (buffer1.data (), buffer2.data (), numSamples * 8);
			P1[5].Downsample (buffer2.data (), buffer1.data (), numSamples * 4);
			P1[6].Downsample (buffer1.data (), buffer2.data (), numSamples * 2);
			P1[7].Downsample (buffer2.data (), buffer1.data (), numSamples);
		}

		F2L.process (buffer1.data (), buffer1.data (), newf2, numSamples);

		mix (out1, buffer1.data (), in1, m1 * PostGain, m2, numSamples);

		/////////////////////////////////////////////////////////
		// right

		amp (in2, buffer1.data (), noise.data (), PreGain, numSamples);

		F1R.process (buffer1.data (), buffer1.data (), newf1, numSamples);

		if (!oversample)
			shaper.process (buffer1.data (), buffer1.data (), numSamples);
		else
		{
			P2[0].Upsample (buffer1.data (), buffer2.data (), numSamples);
			P2[1].Upsample (buffer2.data (), buffer1.data (), numSamples * 2);
			P2[2].Upsample (buffer1.data (), buffer2.data (), numSamples * 4);
			P2[3].Upsample (buffer2.data (), buffer1.data (), numSamples * 8);

			shaper.process (buffer1.data (), buffer1.data (), numSamples * 16);

			P2[4].Downsample (buffer1.data (), buffer2.data (), numSamples * 8);
			P2[5].Downsample (buffer2.data (), buffer1.data (), numSamples * 4);
			P2[6].Downsample (buffer1.data (), buffer2.data (), numSamples * 2);
			P2[7].Downsample (buffer2.data (), buffer1.data (), numSamples);
		}

		F2R.process (buffer1.data (), buffer1.data (), newf2, numSamples);

		mix (out2, buffer1.data (), in2, m1 * PostGain, m2, numSamples);
	}

	Shaper<FloatT>& getShaper () { return shaper; }

	SMTG_ALWAYS_INLINE static FloatT gainToDB (FloatT mm)
	{
		FloatT db;
		mm = 100.f - mm * 100.f;
		if (mm <= 0.f)
		{
			db = 10.f;
		}
		else if (mm < 48.f)
		{
			db = 10.f - 5.f / 12.f * mm;
		}
		else if (mm < 84.f)
		{
			db = -10.f - 10.f / 12.f * (mm - 48.f);
		}
		else if (mm < 96.f)
		{
			db = -40.f - 20.f / 12.f * (mm - 84.f);
		}
		else if (mm < 100.f)
		{
			db = -60.f - 35.f * (mm - 96.f);
		}
		else
			db = -200.f;
		return db;
	}

private:
	SMTG_ALWAYS_INLINE static FloatT dB2lin (FloatT f) { return std::pow (10, (f / 20.)); }

	SMTG_ALWAYS_INLINE static FloatT gainMapScaled (FloatT mm)
	{
		auto db = gainToDB (mm);
		return dB2lin (db);
	};
	SMTG_ALWAYS_INLINE void amp (FloatT* input, FloatT* output, FloatT* noise, FloatT amount,
								 int32_t nSamp) const
	{
		int32_t i;
		for (i = 0; i < nSamp / 4; i++)
		{
			output[0] = input[0] * amount + noise[0];
			output[1] = input[1] * amount + noise[1];
			output[2] = input[2] * amount + noise[2];
			output[3] = input[3] * amount + noise[3];

			output += 4;
			input += 4;
			noise += 4;
		}

		for (i = 0; i < nSamp % 4; i++)
		{
			output[i] = (input[i] + noise[i]) * amount;
		}
	}

	SMTG_ALWAYS_INLINE void mix (FloatT* output, FloatT* in1, FloatT* in2, FloatT a1, FloatT a2,
								 int32_t nSamp) const
	{
		int32_t i;
		for (i = 0; i < nSamp / 4; i++)
		{
			output[0] = in1[0] * a1 + in2[0] * a2;
			output[1] = in1[1] * a1 + in2[1] * a2;
			output[2] = in1[2] * a1 + in2[2] * a2;
			output[3] = in1[3] * a1 + in2[3] * a2;

			output += 4;
			in1 += 4;
			in2 += 4;
		}

		for (i = 0; i < nSamp % 4; i++)
			output[i] = in1[i] * a1 + in2[i] * a2;
	}

	static constexpr size_t FRAME_SIZE = 64;

	Shaper<FloatT> shaper;
	ButterXOver F1L, F2L, F1R, F2R;
	std::array<Polyphase<FloatT>, 8> P1, P2;

	FloatT fOffset {};
	std::array<FloatT, FRAME_SIZE * 16> buffer1;
	std::array<FloatT, FRAME_SIZE * 16> buffer2;
	std::array<FloatT, FRAME_SIZE> noise;
	int32_t previous_oversample {0};

	CyanideParameters& parameter;
};

using CyanideAlgoFloat = CyanideAlgo<float>;
using CyanideAlgoDouble = CyanideAlgo<double>;

//------------------------------------------------------------------------
} // SmartElectronix
