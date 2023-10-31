/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#pragma once

#include "vst3utils/enum_array.h"
#include "vst3utils/norm_plain_conversion.h"
#include "vst3utils/parameter_description.h"
#include "vst3utils/smooth_value.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/vsttypes.h"
#include <array>
#include <cmath>
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createSupaPhaserProcessor (void*);
Steinberg::FUnknown* createSupaPhaserController (void*);

static DECLARE_UID (SupaPhaserProcessorUID, 0x9584D4AD, 0x5E0F427E, 0x85269845, 0x6D6B4782);
static DECLARE_UID (SupaPhaserControllerUID, 0x8FEAE068, 0xC124452C, 0xBE86A565, 0x24DD74D0);

using Steinberg::Vst::ParamID;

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

	enum_end,
};
using SupaPhaserParameters =
	vst3utils::enum_array<vst3utils::smooth_value<double>, SupaPhaserParam>;

//------------------------------------------------------------------------
inline constexpr ParamID asIndex (SupaPhaserParam param) { return static_cast<ParamID> (param); }

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 2> ExtendStrings = {u"small", u"large"};

//------------------------------------------------------------------------
static const constexpr std::array<const char16_t*, 4> InvertStrings = {
    u"wet 0 / feed 0", u"wet 0 / feed 1", u"wet 1 / feed 0", u"wet 1 / feed 1"};

using vst3utils::param::linear_functions;
using vst3utils::param::list_description;
using vst3utils::param::range_description;
using vst3utils::param::steps_description;
using vst3utils::param::steps_functions;

//------------------------------------------------------------------------
static constexpr std::array<vst3utils::param::description, SupaPhaserParameters::count ()>
	supaPhaserParameterDescriptions = {{
		{range_description (u"attack", 1., linear_functions<1, 400> (), 0)},
		{range_description (u"release", 200., linear_functions<1, 1000> (), 0)},
		{range_description (u"minEnv", 0., linear_functions<0, 100> (), 0, u"%")},
		{range_description (u"maxEnv", 100., linear_functions<0, 100> (), 0, u"%")},
		{range_description (u"mixture", 0., linear_functions<0, 100> (), 0, u"%")},
		{range_description (u"freq", 50., linear_functions<0, 100> (), 3)},
		{range_description (u"minfreq", 10., linear_functions<0, 100> (), 0, u"%")},
		{range_description (u"maxfreq", 80., linear_functions<0, 100> (), 0, u"%")},
		{list_description (u"extend", 0, ExtendStrings)},
		{range_description (u"stereo", 180., linear_functions<0, 360> (), 0)},
		{steps_description (u"nStages", 10, steps_functions<20, 3> ())},
		{range_description (u"distort", 0., linear_functions<0, 100> (), 0)},
		{range_description (u"feed", 40., linear_functions<0, 100> (), 0, u"%")},
		{range_description (u"drywet", 0., linear_functions<-100, 100> (), 0, u"%")},
		{range_description (u"gain", 76, linear_functions<0, 100> (), 0)},
		{list_description (u"invert", 0, InvertStrings)},
		{list_description (u"bypass", 0, vst3utils::param::strings_on_off)},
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

std::optional<SupaPhaserParameters> loadSupaPhaserState (Steinberg::IBStream* stream);
bool saveSupaPhaserState (const SupaPhaserParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix
