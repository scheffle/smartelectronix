
#pragma once

#include "vst3utils/enum_array.h"
#include "vst3utils/norm_plain_conversion.h"
#include "vst3utils/parameter_description.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/vsttypes.h"
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createCrazyIvanProcessor (void*);
Steinberg::FUnknown* createCrazyIvanController (void*);

static DECLARE_UID (CrazyIvanProcessorUID, 0x01BC1451, 0xAAC140D1, 0xB7D04B9C, 0xE3D16228);
static DECLARE_UID (CrazyIvanControllerUID, 0x21F5E6E9, 0x52BA4D1D, 0xB1215DAD, 0x11FB98C2);

using Steinberg::Vst::ParamID;

//------------------------------------------------------------------------
template <typename FloatT>
SMTG_ALWAYS_INLINE FloatT sq (FloatT x)
{
	return x * x * x;
};

//------------------------------------------------------------------------
enum class CrazyIvanParam
{
	Murder,
	Bits,
	And,
	Xor,
	Power,
	Freq1,
	Dfreq1,
	Vibfreq,
	Dvibfreq,
	Feed1,
	Freq2,
	Mindelay,
	Maxdelay,
	Dist,
	Damp,
	Feed2,
	Limiter,
	Attack,
	Release,
	Amp,
	Drywet,
	Randomize,

	Bypass,

	enum_end
};
using CrazyIvanParameters = vst3utils::enum_array<double, CrazyIvanParam>;

//------------------------------------------------------------------------
inline constexpr ParamID asIndex (CrazyIvanParam param) { return static_cast<ParamID> (param); }

using vst3utils::param::linear_functions;
using vst3utils::param::list_description;
using vst3utils::param::range;
using vst3utils::param::steps_functions;

//------------------------------------------------------------------------
static constexpr std::array<vst3utils::param::description, CrazyIvanParameters::count ()>
	crazyIvanParameterDescriptions = {{
		{list_description (u"bitmurderer", 0., vst3utils::param::strings_on_off)},
		{range_description (u"bitmask", 0., linear_functions<0, static_cast<int> (32768 * 0.49)> (),
							0)},
		{list_description (u"AND", 0., vst3utils::param::strings_on_off)},
		{list_description (u"OR", 0., vst3utils::param::strings_on_off)},
		{list_description (u"power", 0., vst3utils::param::strings_on_off)},
		{range_description (u"frequency 1", 0., linear_functions<0, 300> (), 0, u"Hz")},
		{range_description (u"diff frequency 1", 0., linear_functions<0, 300> (), 0, u"Hz")},
		{range_description (u"vib frequency", 0., linear_functions<0, 10> (), 1, u"Hz")},
		{range_description (u"diff vib frequency", 0., linear_functions<0, 10> (), 1, u"Hz")},
		{range_description (u"feedback 1", 0., linear_functions<0, 99> (), 0)},
		{range_description (u"frequency 2", 0., linear_functions<0, 99> (), 0, u"Hz")},
		{range_description (u"min delay", 0., linear_functions<0, 10> (), 0, u"samples")},
		{range_description (u"max delay", 0., linear_functions<0, 15000> (), 0, u"samples")},
		{range_description (u"distortion", 0., linear_functions<0, 30> (), 0)},
		{range_description (u"damping", 0., linear_functions<0, 100> (), 0)},
		{range_description (u"feedback 1", 0., linear_functions<0, 99> (), 0)},
		{range_description (u"limiter", 0., linear_functions<0, 100> (), 0, u"amount")},
		{range_description (u"attack", 0., linear_functions<0, 200> (), 0, u"ms")},
		{range_description (u"release", 0., linear_functions<0, 200> (), 0, u"ms")},
		{range_description (u"amplify", 0., linear_functions<0, 2> (), 2, u"dB")},
		{range_description (u"drywet", 50., linear_functions<-100, 100> (), 0)},
		{list_description (u"randomize", 0., vst3utils::param::strings_on_off)},
		{list_description (u"bypass", 0., vst3utils::param::strings_on_off)},
	}};

std::optional<CrazyIvanParameters> loadCrazyIvanState (Steinberg::IBStream* stream);
bool saveCrazyIvanState (const CrazyIvanParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix
