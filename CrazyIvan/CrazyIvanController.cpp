#include "../vst3/parameter.h"
#include "CrazyIvanCommon.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "base/source/fstreamer.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VST3;

//------------------------------------------------------------------------
struct CrazyIvanController final : public EditControllerEx1
{
	using Parameter = VST3::Parameter;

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
		if (auto params = loadCrazyIvanState (state))
		{
			for (auto i = 0; i < asIndex (CrazyIvanParam::Count); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->at (i));
			}
			return kResultTrue;
		}
		return kInternalError;
	}
	void createParameters ()
	{
		for (auto pid = 0; pid < asIndex (CrazyIvanParam::Count); ++pid)
		{
			auto param = new Parameter (pid, crazyIvanParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		parameters.getParameter (asIndex (CrazyIvanParam::Bypass))->getInfo ().flags |=
		    Vst::ParameterInfo::kIsBypass;
#if 0
		auto param =
		    static_cast<Parameter*> (parameters.getParameter (asIndex (CrazyIvanParam::Granularity)));
		assert (param);
		param->setCustomToPlainFunc ([&] (const Parameter& param, Vst::ParamValue norm) {
			return (1 << (int32_t) (norm * (7 /*BITSLIDES*/ + 0.5f)));
		});
#endif
	}
};

//------------------------------------------------------------------------
FUnknown* createCrazyIvanController (void*)
{
	auto instance = new CrazyIvanController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'stri';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<CrazyIvanParameters> loadCrazyIvanState (Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	int32 id;
	if (!s.readInt32 (id) || id != stateID)
		return {};
	int32 version;
	if (!s.readInt32 (version) || version > stateVersion) // future build?
		return {};
	CrazyIvanParameters result;
	for (auto& p : result)
	{
		double value;
		if (!s.readDouble (value))
			return {};
		p = value;
	}
	return {result};
}

//------------------------------------------------------------------------
bool saveCrazyIvanState (const CrazyIvanParameters& parameter, Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	s.writeInt32 (stateID);
	s.writeInt32 (stateVersion);
	for (const auto& p : parameter)
	{
		s.writeDouble (p);
	}
	return true;
}

//------------------------------------------------------------------------
} // SmartElectronix
