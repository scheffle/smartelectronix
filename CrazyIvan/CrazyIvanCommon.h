
#pragma once

#include "../vst3/paramdesc.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createCrazyIvanProcessor (void*);
Steinberg::FUnknown* createCrazyIvanController (void*);

static DECLARE_UID (CrazyIvanProcessorUID, 0x01BC1451, 0xAAC140D1, 0xB7D04B9C, 0xE3D16228);
static DECLARE_UID (CrazyIvanControllerUID, 0x21F5E6E9, 0x52BA4D1D, 0xB1215DAD, 0x11FB98C2);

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

	Count
};
using CrazyIvanParameters = VST3::EnumArray<double, CrazyIvanParam>;

//------------------------------------------------------------------------
inline constexpr int32_t asIndex (CrazyIvanParam param)
{
	return static_cast<int32_t> (param);
}

//------------------------------------------------------------------------
static constexpr std::array<VST3::ParamDesc, asIndex (CrazyIvanParam::Count)>
    crazyIvanParameterDescriptions = {{
        {u"bitmurderer", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"bitmask", 0., {VST3::Range {0., 1. * 32768. * 0.49, 0}}},
        {u"AND", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"OR", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"power", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"frequency 1", 0., {VST3::Range {0., 300., 0, u"Hz"}}},
        {u"diff frequency 1", 0., {VST3::Range {0., 300., 0, u"Hz"}}},
        {u"vib frequency", 0., {VST3::Range {0., 10., 1, u"Hz"}}},
        {u"diff vib frequency", 0., {VST3::Range {0., 10., 1, u"Hz"}}},
        {u"feedback 1", 0., {VST3::Range {0., 99., 0}}},
        {u"frequency 2", 0., {VST3::Range {0., 99., 0, u"Hz"}}},
        {u"min delay", 0., {VST3::Range {0., 10., 0, u"samples"}}},
        {u"max delay", 0., {VST3::Range {0., 15000., 0, u"samples"}}},
        {u"distortion", 0., {VST3::Range {0., 30., 0}}},
        {u"damping", 0., {VST3::Range {0., 100., 0}}},
        {u"feedback 1", 0., {VST3::Range {0., 99., 0}}},
        {u"limiter", 0., {VST3::Range {0., 100., 0, u"amount"}}},
        {u"attack", 0., {VST3::Range {0., 200., 0, u"ms"}}},
        {u"release", 0., {VST3::Range {0., 200., 0, u"ms"}}},
        {u"amplify", 0., {VST3::Range {0., 2., 2, u"dB"}}},
        {u"drywet", 0., {VST3::Range {-100., 100., 0}}},
        {u"randomize", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"bypass", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
    }};

std::optional<CrazyIvanParameters> loadCrazyIvanState (Steinberg::IBStream* stream);
bool saveCrazyIvanState (const CrazyIvanParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix
