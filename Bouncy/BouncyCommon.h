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

Steinberg::FUnknown* createBouncyProcessor (void*);
Steinberg::FUnknown* createBouncyController (void*);

static DECLARE_UID (BouncyProcessorUID, 0x23F57EFC, 0x4B3240C2, 0xBE1DB7BB, 0x0423AE0A);
static DECLARE_UID (BouncyControllerUID, 0x11D96AF9, 0x5D304C67, 0xBE850427, 0x1E977734);

using Steinberg::Vst::ParamID;

//------------------------------------------------------------------------
enum class BouncyParam
{
	MaxDelay,
	DelayShape,
	AmpShape,
	RandAmp,
	RenewRand,

	Bypass,

	enum_end,
};

static constexpr auto NUM_BEATS = 16.;

using BouncyParameters = vst3utils::enum_array<double, BouncyParam>;

//------------------------------------------------------------------------
inline constexpr ParamID asIndex (BouncyParam param) { return static_cast<ParamID> (param); }

using vst3utils::param::linear_functions;
using vst3utils::param::list_description;
using vst3utils::param::range_description;

//------------------------------------------------------------------------
static constexpr std::array<vst3utils::param::description, BouncyParameters::count ()>
	bouncyParameterDescriptions = {{
		{range_description (u"Max Delay", 0., linear_functions<0, 16> (), 2, u"beats")},
		{range_description (u"Delay Shape", 0., linear_functions<-1, 1> (), 1)},
		{range_description (u"Amp Shape", 0., linear_functions<-1, 1> (), 1)},
		{list_description (u"Rand Amp", 0, vst3utils::param::strings_on_off)},
		{list_description (u"Renew Rand", 0, vst3utils::param::strings_on_off)},
		{list_description (u"Bypass", 0, vst3utils::param::strings_on_off)},
	}};

std::optional<BouncyParameters> loadBouncyState (Steinberg::IBStream* stream);
bool saveBouncyState (const BouncyParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix
