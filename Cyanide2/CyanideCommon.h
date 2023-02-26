
#pragma once

#include "../vst3/paramdesc.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include <array>
#include <cmath>
#include <optional>

//------------------------------------------------------------------------
namespace SmartElectronix {

Steinberg::FUnknown* createCyanideProcessor (void*);
Steinberg::FUnknown* createCyanideController (void*);

static DECLARE_UID (CyanideProcessorUID, 0x81F6AA30, 0x9FA44DF6, 0x8D83C8DE, 0x72555C30);
static DECLARE_UID (CyanideControllerUID, 0x116CB059, 0xA17B4978, 0x8B2672D5, 0xC3D5AB22);

static constexpr size_t CyanideMaxSplines = 50;

//------------------------------------------------------------------------
enum class CyanideParam
{
	Bypass,
	PreGain,
	PreFilter,
	PostGain,
	PostFilter,
	PreType,
	PostType,
	DryWet,
	OverSample,

	Count
};
using CyanideParameters = VST3::EnumArray<VST3::SmoothParameter, CyanideParam>;

//------------------------------------------------------------------------
inline constexpr size_t asIndex (CyanideParam param)
{
	return static_cast<size_t> (param);
}

static const constexpr std::array<const char16_t*, 2> OversampleStrings = {
    u"No oversampling", u"16 times oversampling"};

//------------------------------------------------------------------------
static constexpr std::array<VST3::ParamDesc, asIndex (CyanideParam::Count)>
    cyanideParameterDescriptions = {{
        {u"bypass", 0., {VST3::StepCount {1}}, VST3::OnOffStrings.data ()},
        {u"PreGain", 0.8, {VST3::Range {0., 100., 0, u"dB"}}},
        {u"PreFilter", 1., {VST3::Range {0., 100., 0, u"Hz"}}},
        {u"PostGain", 0.8, {VST3::Range {0., 100., 0, u"dB"}}},
        {u"PostFilter", 1., {VST3::Range {0., 100., 0, u"Hz"}}},
        {u"PreType", 0., {VST3::Range {-100., 100., 0}}},
        {u"PostType", 0., {VST3::Range {-100., 100., 0}}},
        {u"DryWet", 1., {VST3::Range {0., 100., 0}}},
        {u"OverSample", 1., {VST3::StepCount {1}}, OversampleStrings.data ()},
    }};

//------------------------------------------------------------------------
template <typename FloatT>
struct SplinePoint
{
	FloatT x;
	FloatT y;
};

//------------------------------------------------------------------------
struct SplinePointDataSet
{
	using SplinePoint = SplinePoint<double>;
	static constexpr size_t MaxPoints = CyanideMaxSplines;
	static constexpr int32_t degree = 4;

	std::array<SplinePoint, MaxPoints> points;
	int32_t numPoints {2};

	SplinePointDataSet () { reset (); }
	void reset ()
	{
		numPoints = 2;
		points[0].x = 0;
		points[0].y = 1;
		points[1].x = 1;
		points[1].y = 0;
	}
};

std::optional<std::pair<CyanideParameters, SplinePointDataSet>> loadCyanideState (
    Steinberg::IBStream* stream);
bool saveCyanideState (const CyanideParameters& parameter, const SplinePointDataSet& data,
                       Steinberg::IBStream* stream);

std::optional<SplinePointDataSet> dataSetFromMessage (Steinberg::Vst::IMessage& message);
bool fillMessageWithDataSet (Steinberg::Vst::IMessage& message, const SplinePointDataSet& data);

//------------------------------------------------------------------------
} // SmartElectronix
