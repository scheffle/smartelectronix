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

Steinberg::FUnknown* createSmexoscopeProcessor (void*);
Steinberg::FUnknown* createSmexoscopeController (void*);

static DECLARE_UID (SmexoscopeProcessorUID, 0xDEB6836D, 0x6DEA4DCE, 0xADC6C52D, 0x4E5F1970);
static DECLARE_UID (SmexoscopeControllerUID, 0xD1F06683, 0xADA042D5, 0x95D99759, 0xA462D02C);

using Steinberg::Vst::ParamID;

//------------------------------------------------------------------------
enum class SmexoscopeParam
{
	TriggerSpeed,
	TriggerType,
	TriggerLevel,
	TriggerLimit,
	TimeWindow,
	AmpWindow,
	SyncDraw,
	Channel,
	Freeze,
	DCKill,

	Bypass,

	enum_end,
};

using SmexoscopeParameters = vst3utils::enum_array<double, SmexoscopeParam>;

//------------------------------------------------------------------------
inline constexpr ParamID asIndex (SmexoscopeParam param) { return static_cast<ParamID> (param); }

static const constexpr std::array<const char16_t*, 4> TriggerTypeStrings = {
	u"Free", u"Rising", u"Falling", u"Internal"};
static const constexpr std::array stringsLeftRight = {u"Left", u"Right"};

using vst3utils::gain_to_db;
using vst3utils::param::db_functions;
using vst3utils::param::linear_functions;
using vst3utils::param::list_description;
using vst3utils::param::range_description;

//------------------------------------------------------------------------
static constexpr std::array<vst3utils::param::description, SmexoscopeParameters::count ()>
	smexoscopeParameterDescriptions = {{
		{range_description (u"Internal Trigger Speed", 0.5, linear_functions<0, 1> (), 2)},
		{list_description (u"Trigger Type", 0, TriggerTypeStrings)},
		{range_description (u"Trigger Level", 0., linear_functions<-100, 100> (), 0)},
		{range_description (u"Trigger Limit", 50., linear_functions<0, 100> (), 1)},
		{range_description (u"Time", 75., linear_functions<0, 100> (), 2)},
		{range_description (u"Amp", 50., linear_functions<0, 100> (), 2)},
		{list_description (u"Sync Redraw", 0, vst3utils::param::strings_on_off)},
		{list_description (u"Channel", 0, stringsLeftRight)},
		{list_description (u"Freeze", 0, vst3utils::param::strings_on_off)},
		{list_description (u"DC Killer", 0, vst3utils::param::strings_on_off)},
		{list_description (u"Bypass", 0, vst3utils::param::strings_on_off)},
	}};

std::optional<SmexoscopeParameters> loadSmexoscopeState (Steinberg::IBStream* stream);
bool saveSmexoscopeState (const SmexoscopeParameters& parameter, Steinberg::IBStream* stream);

//------------------------------------------------------------------------
struct SmexoscopeExchangeData
{
	uint32_t sampleRate;
	int64_t systemTime;
	uint32_t numSamples;
	float samples[0];
};

//------------------------------------------------------------------------
static constexpr int32_t calculateSmexoscopeExchangeDataSize (uint32_t maxNumSamples)
{
	return sizeof (SmexoscopeExchangeData) + (maxNumSamples * sizeof (float));
}

//------------------------------------------------------------------------
} // SmartElectronix
