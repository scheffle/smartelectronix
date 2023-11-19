
#pragma once

#include "vst3utils/enum_array.h"
#include "vst3utils/norm_plain_conversion.h"
#include "vst3utils/parameter_description.h"
#include "vst3utils/smooth_value.h"
#include "vst3utils/message.h"

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/vsttypes.h"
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

using Steinberg::Vst::ParamID;
using Message = vst3utils::message;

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

	enum_end
};
using CyanideParameters = vst3utils::enum_array<vst3utils::smooth_value<double>, CyanideParam>;

//------------------------------------------------------------------------
inline constexpr size_t asIndex (CyanideParam param) { return static_cast<size_t> (param); }

static const constexpr std::array<const char16_t*, 2> OversampleStrings = {
	u"No oversampling", u"16 times oversampling"};

using vst3utils::param::linear_functions;
using vst3utils::param::list_description;
using vst3utils::param::range_description;
using vst3utils::param::steps_functions;

//------------------------------------------------------------------------
static constexpr std::array<vst3utils::param::description, CyanideParameters::count ()>
	cyanideParameterDescriptions = {{
		{list_description (u"bypass", 0., vst3utils::param::strings_on_off)},
		{range_description (u"PreGain", 80., linear_functions<0, 100> (), 0, u"dB")},
		{range_description (u"PreFilter", 100., linear_functions<0, 100> (), 0, u"Hz")},
		{range_description (u"PostGain", 80., linear_functions<0, 100> (), 0, u"dB")},
		{range_description (u"PostFilter", 100., linear_functions<0, 100> (), 0, u"Hz")},
		{range_description (u"PreType", -100., linear_functions<-100, 100> (), 0)},
		{range_description (u"PostType", -100., linear_functions<-100, 100> (), 0)},
		{range_description (u"DryWet", 100., linear_functions<0, 100> (), 0)},
		{list_description (u"OverSample", 1, OversampleStrings)},
	}};

//------------------------------------------------------------------------
template<typename FloatT>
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

std::optional<std::pair<CyanideParameters, SplinePointDataSet>>
	loadCyanideState (Steinberg::IBStream* stream);
bool saveCyanideState (const CyanideParameters& parameter, const SplinePointDataSet& data,
					   Steinberg::IBStream* stream);

std::optional<SplinePointDataSet> dataSetFromMessage (Message message);
bool fillMessageWithDataSet (Message message, const SplinePointDataSet& data);

//------------------------------------------------------------------------
} // SmartElectronix
