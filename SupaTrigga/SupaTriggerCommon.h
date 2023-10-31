
#pragma once

#include "vst3utils/enum_array.h"
#include "vst3utils/norm_plain_conversion.h"
#include "vst3utils/parameter_description.h"
#include "vst3utils/smooth_value.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/vsttypes.h"
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createSupaTriggerProcessor (void*);
Steinberg::FUnknown* createSupaTriggerController (void*);

static DECLARE_UID (SupaTriggerProcessorUID, 0x21732A4C, 0x20234168, 0x83EC373F, 0xBB12E17A);
static DECLARE_UID (SupaTriggerControllerUID, 0x3AEC155F, 0xBAE0407C, 0x87FF5A21, 0x146666E2);

using Steinberg::Vst::ParamID;

//------------------------------------------------------------------------
enum class SupaTriggerParam
{
	Granularity,
	ProbRearrange,
	ProbReverse,
	ProbSpeed,
	Speed,
	ProbRepeat,
	ProbSilence,
	InstantReverse,
	InstantSpeed,
	InstantRepeat,

	Bypass,

	enum_end
};
using SupaTriggerParameters =
	vst3utils::enum_array<vst3utils::smooth_value<double>, SupaTriggerParam>;

//------------------------------------------------------------------------
inline constexpr ParamID asIndex (SupaTriggerParam param) { return static_cast<ParamID> (param); }

using vst3utils::param::linear_functions;
using vst3utils::param::list_description;
using vst3utils::param::range_description;

//------------------------------------------------------------------------
static constexpr std::array<vst3utils::param::description, SupaTriggerParameters::count ()>
	supaTriggaParameterDescriptions = {{
		{range_description (u"granularity", 0., linear_functions<0, 100> (), 0, u"slices/measure")},
		{range_description (u"rearrange prob", 1., linear_functions<1, 100> (), 0, u"%")},
		{range_description (u"reverse prob", 0., linear_functions<0, 100> (), 0, u"%")},
		{range_description (u"slow prob", 0., linear_functions<0, 100> (), 0, u"%")},
		{range_description (u"slow-speed", 4., linear_functions<4, 0> (), 2, u"S")},
		{range_description (u"repeat prob", 0., linear_functions<0, 100> (), 0, u"%")},
		{range_description (u"silence prob", 0., linear_functions<0, 100> (), 0, u"%")},
		{list_description (u"instant reverse", 0, vst3utils::param::strings_on_off)},
		{list_description (u"instant slow", 0, vst3utils::param::strings_on_off)},
		{list_description (u"instant repeat", 0, vst3utils::param::strings_on_off)},
		{list_description (u"bypass", 0, vst3utils::param::strings_on_off)},
	}};

std::optional<SupaTriggerParameters> loadSupaTriggerState (Steinberg::IBStream* stream);
bool saveSupaTriggerState (const SupaTriggerParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix
