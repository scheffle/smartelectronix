
#pragma once

#include "../vst3/paramdesc.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createSupaTriggerProcessor (void*);
Steinberg::FUnknown* createSupaTriggerController (void*);

static DECLARE_UID (SupaTriggerProcessorUID, 0x21732A4C, 0x20234168, 0x83EC373F, 0xBB12E17A);
static DECLARE_UID (SupaTriggerControllerUID, 0x3AEC155F, 0xBAE0407C, 0x87FF5A21, 0x146666E2);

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

	Count
};
using SupaTriggerParameters = VST3::EnumArray<VST3::SmoothParameter, SupaTriggerParam>;

//------------------------------------------------------------------------
inline constexpr size_t asIndex (SupaTriggerParam param)
{
	return static_cast<size_t> (param);
}

//------------------------------------------------------------------------
static constexpr std::array<VST3::ParamDesc, asIndex (SupaTriggerParam::Count)>
    supaTriggaParameterDescriptions = {{
        {u"granularity", 0., {VST3::Range {0., 100., 0, u"slices/measure"}}},
        {u"rearrange prob", 0., {VST3::Range {1., 100., 0, u"%"}}},
        {u"reverse prob", 0., {VST3::Range {0., 100., 0, u"%"}}},
        {u"slow prob", 0., {VST3::Range {0., 100., 0, u"%"}}},
        {u"slow-speed", 0., {VST3::Range {4.04, 0.04, 2, u"S"}}},
        {u"repeat prob", 0., {VST3::Range {0., 100., 0, u"%"}}},
        {u"silence prob", 0., {VST3::Range {0., 100., 0, u"%"}}},
        {u"instant reverse", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"instant slow", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"instant repeat", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"bypass", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
    }};

std::optional<SupaTriggerParameters> loadSupaTriggerState (Steinberg::IBStream* stream);
bool saveSupaTriggerState (const SupaTriggerParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix
