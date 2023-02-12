
#include "../vst3/parameter.h"

#include "MadshiftaCommon.h"
#include "vstgui/plugin-bindings/vst3editor.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "base/source/fstreamer.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VST3;

//------------------------------------------------------------------------
struct MadshiftaController final : public EditControllerEx1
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
		if (auto params = loadMadshiftaState (state))
		{
			for (auto i = 0; i < asIndex (MadshiftaParam::Count); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->at (i).getValue ());
			}
			return kResultTrue;
		}
		return kInternalError;
	}
	void createParameters ()
	{
		for (auto pid = 0; pid < asIndex (MadshiftaParam::Count); ++pid)
		{
			auto param = new Parameter (pid, madshiftaParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		parameters.getParameter (asIndex (MadshiftaParam::Bypass))->getInfo ().flags |=
		    Vst::ParameterInfo::kIsBypass;
	}
	IPlugView* createView (FIDString name) override
	{
		return new VSTGUI::VST3Editor (this, "Madshifta", "Madshifta.uidesc");
	}
};

//------------------------------------------------------------------------
FUnknown* createMadshiftaController (void*)
{
	auto instance = new MadshiftaController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'mads';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<MadshiftaParameters> loadMadshiftaState (Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	int32 id;
	if (!s.readInt32 (id) || id != stateID)
		return {};
	int32 version;
	if (!s.readInt32 (version) || version > stateVersion) // future build?
		return {};
	MadshiftaParameters result;
	for (auto& p : result)
	{
		double value;
		if (!s.readDouble (value))
			return {};
		p.setValue (value);
	}
	return {result};
}

//------------------------------------------------------------------------
bool saveMadshiftaState (const MadshiftaParameters& parameter, Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	s.writeInt32 (stateID);
	s.writeInt32 (stateVersion);
	for (const auto& p : parameter)
	{
		s.writeDouble (p.getValue ());
	}
	return true;
}

//------------------------------------------------------------------------
} // SmartElectronix
