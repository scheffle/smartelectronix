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
#include <array>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createSupaPhaserProcessor (void*);
Steinberg::FUnknown* createSupaPhaserController (void*);

static DECLARE_UID (SupaPhaserProcessorUID, 0x9584D4AD, 0x5E0F427E, 0x85269845, 0x6D6B4782);
static DECLARE_UID (SupaPhaserControllerUID, 0x8FEAE068, 0xC124452C, 0xBE86A565, 0x24DD74D0);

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

	Count,
};
using ParameterArray =
    EnumArray<double, static_cast<size_t> (SupaPhaserParam::Count), SupaPhaserParam>;

//------------------------------------------------------------------------
inline constexpr size_t asIndex (SupaPhaserParam param)
{
	return static_cast<size_t> (param);
}

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 4> InvertStrings = {
    u"wet 0 / feed 0", u"wet 0 / feed 1", u"wet 1 / feed 0", u"wet 1 / feed 1"};

//------------------------------------------------------------------------
static constexpr std::array<VST3::ParamDesc, asIndex (SupaPhaserParam::Count)>
    parameterDescriptions = {{
        {u"attack", 0., nullptr, {VST3::Range {1., 400.}}},
        {u"release", 0.2, nullptr, {VST3::Range {1., 1000.}}},
        {u"minEnv", 0., nullptr, {VST3::Range {0., 100.}}},
        {u"maxEnv", 1., nullptr, {VST3::Range {0., 100.}}},
        {u"mixture", 0., nullptr, {VST3::Range {0., 100.}}},
        {u"freq", 0.5, nullptr, {VST3::Range {0., 100.}}},
        {u"minfreq", 0.1, nullptr, {VST3::Range {0., 100.}}},
        {u"maxfreq", 0.8, nullptr, {VST3::Range {0., 100.}}},
        {u"extend", 0., nullptr, {VST3::StepCount {1}}},
        {u"stereo", 0.5, nullptr, {VST3::Range {0., 360.}}},
        {u"nStages", 0.347826, nullptr, {VST3::StepCount {20, 3}}},
        {u"distort", 0., nullptr, {VST3::Range {0., 100.}}},
        {u"feed", 0.4, nullptr, {VST3::Range {0., 100.}}},
        {u"drywet", 0.5, nullptr, {VST3::Range {-100., 100.}}},
        {u"gain", 0.76, nullptr, {VST3::Range {0., 100.}}},
        {u"invert", 0., nullptr, {VST3::StepCount {3}}, InvertStrings.data ()},
    }};

//------------------------------------------------------------------------
struct Invert
{
	bool feed {false};
	bool wet {false};
};
static constexpr std::array<Invert, 4> InvertArray = {
    {{false, false}, {true, false}, {false, true}, {true, true}}};

//------------------------------------------------------------------------
} // SmartElectronix
