/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#pragma once

#include "../vst3/paramdesc.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include <array>
#include <cmath>
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createSupaPhaserProcessor (void*);
Steinberg::FUnknown* createSupaPhaserController (void*);

static DECLARE_UID (SupaPhaserProcessorUID, 0x9584D4AD, 0x5E0F427E, 0x85269845, 0x6D6B4782);
static DECLARE_UID (SupaPhaserControllerUID, 0x8FEAE068, 0xC124452C, 0xBE86A565, 0x24DD74D0);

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
template <typename T, size_t size, typename EnumT>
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
enum class SupaPhaserParam
{
	Attack,
	Release,
	MinEnv,
	MaxEnv,
	Mixture,

	Freq,
	MinFreq,
	MaxFreq,

	Extend,
	Stereo,
	nStages,

	Distort,
	Feed,
	DryWet,
	Gain,
	Invert,

	Bypass,

	Count,
};
using ParameterArray =
    EnumArray<SmoothParameter, static_cast<size_t> (SupaPhaserParam::Count), SupaPhaserParam>;

//------------------------------------------------------------------------
inline constexpr size_t asIndex (SupaPhaserParam param)
{
	return static_cast<size_t> (param);
}

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 2> ExtendStrings = {u"small", u"large"};
//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 2> OnOffStrings = {u"off", u"on"};

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 4> InvertStrings = {
    u"wet 0 / feed 0", u"wet 0 / feed 1", u"wet 1 / feed 0", u"wet 1 / feed 1"};

//------------------------------------------------------------------------
static constexpr std::array<VST3::ParamDesc, asIndex (SupaPhaserParam::Count)>
    parameterDescriptions = {{
        {u"attack", 0., {VST3::Range {1., 400., 0}}},
        {u"release", 0.2, {VST3::Range {1., 1000., 0}}},
        {u"minEnv", 0., {VST3::Range {0., 100., 0}}},
        {u"maxEnv", 1., {VST3::Range {0., 100., 0}}},
        {u"mixture", 0., {VST3::Range {0., 100., 0}}},
        {u"freq", 0.5, {VST3::Range {0., 100., 3}}},
        {u"minfreq", 0.1, {VST3::Range {0., 100., 0}}},
        {u"maxfreq", 0.8, {VST3::Range {0., 100., 0}}},
        {u"extend", 0., {VST3::StepCount {1}}, ExtendStrings.data ()},
        {u"stereo", 0.5, {VST3::Range {0., 360., 0}}},
        {u"nStages", 0.347826, {VST3::StepCount {20, 3}}},
        {u"distort", 0., {VST3::Range {0., 100., 0}}},
        {u"feed", 0.4, {VST3::Range {0., 100., 0}}},
        {u"drywet", 0.5, {VST3::Range {-100., 100., 0}}},
        {u"gain", 0.76, {VST3::Range {0., 100., 0}}},
        {u"invert", 0., {VST3::StepCount {3}}, InvertStrings.data ()},
        {u"bypass", 0., {VST3::StepCount {1}}, OnOffStrings.data ()},
    }};

//------------------------------------------------------------------------
struct Invert
{
	bool feed {false};
	bool wet {false};
};
static constexpr std::array<Invert, 4> InvertArray = {
    {{false, false}, {true, false}, {false, true}, {true, true}}};

// nice scaling function. Maps [0..1] to [0..max] in a bad way.
// bad, like in good :) It's SLOW but great, use wisely.
template <typename FloatT>
inline FloatT ScaleFreq (FloatT in, FloatT param, FloatT max)
{
	return (FloatT) ((std::exp (in * param) - 1.) / (std::exp (param) - 1.) * max);
}

std::optional<ParameterArray> loadSupaPhaserState (Steinberg::IBStream* stream);
bool saveSupaPhaserState (const ParameterArray& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix
