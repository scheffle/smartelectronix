/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#pragma once

#include "normplain.h"
#include <variant>
#include <array>

//------------------------------------------------------------------------
namespace VST3 {

//------------------------------------------------------------------------
struct Range
{
	double min {0.};
	double max {1.};
	uint32_t precision {1};
	const char16_t* unit {nullptr};
};

//------------------------------------------------------------------------
struct StepCount
{
	uint32_t value {0};
	uint32_t startValue {0};
	const char16_t* unit {nullptr};
};

//------------------------------------------------------------------------
struct ParamDesc
{
	using Norm2ProcNativeFunc = double (*) (double normValue);

	const char16_t* name {nullptr};
	const double defaultNormalized {0.};
	const std::variant<StepCount, Range> rangeOrStepCount {Range {}};
	const char16_t* const* stringList {nullptr};
	const Norm2ProcNativeFunc toNative = [] (double v) { return v; };
};

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 2> OnOffStrings = {u"off", u"on"};

//------------------------------------------------------------------------
struct SmoothParameter
{
	double process ()
	{
		smoothed_value = alpha * value + (1. - alpha) * smoothed_value;
		return smoothed_value;
	}
	void setValue (double v) { value = v; }
	double getValue () const { return value; }

	double operator* () { return smoothed_value; }
	operator double () { return smoothed_value; }

	SmoothParameter& operator= (double v)
	{
		setValue (v);
		return *this;
	}

	void setAlpha (double v) { alpha = v; }

private:
	double alpha {0.1};
	double value {0.};
	double smoothed_value {0.};
};

//------------------------------------------------------------------------
template <typename T, typename EnumT, size_t size = static_cast<size_t> (EnumT::Count)>
struct EnumArray : std::array<T, size>
{
	using Base = std::array<T, size>;

	T& operator[] (EnumT index) { return Base::operator[] (static_cast<size_t> (index)); }
	const T& operator[] (EnumT index) const
	{
		return Base::operator[] (static_cast<size_t> (index));
	}
	const T& operator[] (size_t index) const { return Base::operator[] (index); }
	T& operator[] (size_t index) { return Base::operator[] (index); }

	void set (size_t index, const T& value) { Base::operator[] (index) = value; }
};

//------------------------------------------------------------------------
} // VST3
