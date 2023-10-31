#pragma once

#include "vst3utils/enum_array.h"
#include "vst3utils/norm_plain_conversion.h"
#include "vst3utils/parameter_description.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/vsttypes.h"
#include <array>
#include <cmath>
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createH2OProcessor (void*);
Steinberg::FUnknown* createH2OController (void*);

static DECLARE_UID (H2OProcessorUID, 0x62C9D601, 0x418D4ABF, 0xAD5D8FBD, 0xF61B1A6D);
static DECLARE_UID (H2OControllerUID, 0x30533C4A, 0xDD414859, 0x85103273, 0xD7A6EDFF);

using Steinberg::Vst::ParamID;

//------------------------------------------------------------------------
enum class H2OParam
{
	PreAmp,
	Attack,
	Release,
	Amount,
	PostAmp,
	Saturate,

	Bypass,

	enum_end,
};

using H2OParameters = vst3utils::enum_array<double, H2OParam>;

//------------------------------------------------------------------------
inline constexpr ParamID asIndex (H2OParam param) { return static_cast<ParamID> (param); }

using vst3utils::gain_to_db;
using vst3utils::param::db_functions;
using vst3utils::param::linear_functions;
using vst3utils::param::list_description;
using vst3utils::param::range_description;

//------------------------------------------------------------------------
static constexpr std::array<vst3utils::param::description, H2OParameters::count ()>
	h2oParameterDescriptions = {{
		{range_description (u"Input Gain", gain_to_db (0.5), db_functions (), 2, u"dB")},
		{range_description (u"Attack", 30., linear_functions<0, 100> (), 1, u"ms")},
		{range_description (u"Release", 10., linear_functions<0, 100> (), 1, u"ms")},
		{range_description (u"Amount", 60., linear_functions<0, 100> (), 1, u"%")},
		{range_description (u"Output Gain", gain_to_db (0.6), db_functions (), 2, u"dB")},
		{list_description (u"Saturate", 1, vst3utils::param::strings_on_off)},
		{list_description (u"Bypass", 0, vst3utils::param::strings_on_off)},
	}};

std::optional<H2OParameters> loadH2OState (Steinberg::IBStream* stream);
bool saveH2OState (const H2OParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix


