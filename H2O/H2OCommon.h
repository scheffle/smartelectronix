#pragma once

#include "../vst3/paramdesc.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include <array>
#include <cmath>
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createH2OProcessor (void*);
Steinberg::FUnknown* createH2OController (void*);

static DECLARE_UID (H2OProcessorUID, 0x62C9D601, 0x418D4ABF, 0xAD5D8FBD, 0xF61B1A6D);
static DECLARE_UID (H2OControllerUID, 0x30533C4A, 0xDD414859, 0x85103273, 0xD7A6EDFF);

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
	
	Count,
};

using H2OParameters = VST3::EnumArray<double, H2OParam>;

//------------------------------------------------------------------------
inline constexpr size_t asIndex (H2OParam param)
{
	return static_cast<size_t> (param);
}

static constexpr std::array<VST3::ParamDesc, asIndex (H2OParam::Count)>
    h2oParameterDescriptions = {{
        {u"Input Gain", 0.5, {VST3::Range {0., 100., 1, u"dB"}}},
        {u"Attack", 0.3, {VST3::Range {0., 100., 1, u"ms"}}},
        {u"Release", 0.1, {VST3::Range {0., 100., 1, u"ms"}}},
        {u"Amount", 0.6, {VST3::Range {0., 100., 1, u"%"}}},
        {u"Output Gain", 0.6, {VST3::Range {0., 100., 1, u"dB"}}},
        {u"Saturate", 1., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"Bypass", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
    }};

std::optional<H2OParameters> loadH2OState (Steinberg::IBStream* stream);
bool saveH2OState (const H2OParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
} // SmartElectronix


