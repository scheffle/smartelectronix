#include "SupaTriggerCommon.h"
#include "../vst3/loadvst2state.h"
#include "base/source/fstreamer.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vst3utils/parameter.h"
#include <cassert>

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
struct SupaTriggerController final : public EditControllerEx1
{
	using Parameter = vst3utils::parameter;

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		auto result = EditControllerEx1::initialize (context);
		if (result != kResultTrue)
			return result;

		createParameters ();

		return kResultTrue;
	}
	tresult PLUGIN_API terminate () override { return EditControllerEx1::terminate (); }

	tresult PLUGIN_API setComponentState (IBStream* state) override
	{
		if (auto params = loadSupaTriggerState (state))
		{
			for (auto i = 0; i < SupaTriggerParameters::count (); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->at (i).get ());
			}
			return kResultTrue;
		}
		return kInternalError;
	}
	void createParameters ()
	{
		for (auto pid = 0; pid < SupaTriggerParameters::count (); ++pid)
		{
			auto param = new Parameter (pid, supaTriggaParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		parameters.getParameter (asIndex (SupaTriggerParam::Bypass))->getInfo ().flags |=
			Vst::ParameterInfo::kIsBypass;
		auto param = static_cast<Parameter*> (
			parameters.getParameter (asIndex (SupaTriggerParam::Granularity)));
		assert (param);
		param->set_custom_to_plain_func ([&] (const Parameter& param, Vst::ParamValue norm) {
			return (1 << (int32_t)(norm * (7 /*BITSLIDES*/ + 0.5f)));
		});
	}
};

//------------------------------------------------------------------------
FUnknown* createSupaTriggerController (void*)
{
	auto instance = new SupaTriggerController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'GLTC';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<SupaTriggerParameters> loadSupaTriggerState (Steinberg::IBStream* stream)
{
	if (!stream)
		return {};

	SupaTriggerParameters result;
	if (loadVst2State<SupaTriggerParam, stateID> (*stream, result,
												  asIndex (SupaTriggerParam::Bypass)))
		return {result};

	IBStreamer s (stream, kLittleEndian);
	int32 id;
	if (!s.readInt32 (id) || id != stateID)
		return {};
	int32 version;
	if (!s.readInt32 (version) || version > stateVersion) // future build?
		return {};
	for (auto& p : result)
	{
		double value;
		if (!s.readDouble (value))
			return {};
		p.set (value);
	}
	return {result};
}

//------------------------------------------------------------------------
bool saveSupaTriggerState (const SupaTriggerParameters& parameter, Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	s.writeInt32 (stateID);
	s.writeInt32 (stateVersion);
	for (const auto& p : parameter)
	{
		s.writeDouble (p.get ());
	}
	return true;
}

//------------------------------------------------------------------------
} // SmartElectronix
