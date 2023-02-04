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

//------------------------------------------------------------------------
namespace VST3 {

//------------------------------------------------------------------------
struct Range
{
	double min {0.};
	double max {1.};
	uint32_t precision {1};
};

//------------------------------------------------------------------------
struct StepCount
{
	uint32_t value {0};
	uint32_t startValue {0};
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
} // VST3
