
#include "MadshiftaCommon.h"
#include "../vst3/loadvst2state.h"
#include "base/source/fstreamer.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "public.sdk/source/vst/vsthelpers.h"
#include "vst3utils/parameter.h"
#include "vstgui/plugin-bindings/vst3editor.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VSTGUI;

//------------------------------------------------------------------------
struct MadshiftaController final : EditControllerEx1,
								   VST3EditorDelegate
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
		if (auto params = loadMadshiftaState (state))
		{
			for (auto i = 0; i < MadshiftaParameters::count (); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->at (i).get ());
			}
			return kResultTrue;
		}
		return kInternalError;
	}

	static constexpr int32 stateID = 'mads';
	static constexpr int32 stateVersion = 1;

	tresult PLUGIN_API setState (IBStream* state) override
	{
		IBStreamer s (state, kLittleEndian);
		int32 value;
		if (!s.readInt32 (value) || value != stateID)
			return kResultFalse;
		if (!s.readInt32 (value) || value > stateVersion)
			return kResultFalse; // from future build???
		if (Helpers::isProjectState (state) == kResultTrue)
		{
			double zf;
			if (s.readDouble (zf))
				editorZoomFactor = zf;
		}
		return kResultTrue;
	}

	tresult PLUGIN_API getState (IBStream* state) override
	{
		IBStreamer s (state, kLittleEndian);
		s.writeInt32 (stateID);
		s.writeInt32 (stateVersion);
		s.writeDouble (editorZoomFactor);
		return kResultTrue;
	}

	void createParameters ()
	{
		for (auto pid = 0; pid < MadshiftaParameters::count (); ++pid)
		{
			auto param = new Parameter (pid, madshiftaParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		if (auto param = parameters.getParameter (asIndex (MadshiftaParam::Bypass)))
			param->getInfo ().flags |= Vst::ParameterInfo::kIsBypass;
	}

	void onZoomChanged (VST3Editor* editor, double newZoom) override { editorZoomFactor = newZoom; }

	IPlugView* createView (FIDString name) override
	{
#if VSTGUI_NEWER_THAN(4, 13)
		using EditorClass = AspectRatioVST3Editor;
#else
		using EditorClass = VST3Editor;
#endif
		auto editor = new EditorClass (this, "Madshifta", "Madshifta.uidesc");
		editor->setZoomFactor (editorZoomFactor);
		return editor;
	}

	double editorZoomFactor {1.};
};

//------------------------------------------------------------------------
FUnknown* createMadshiftaController (void*)
{
	auto instance = new MadshiftaController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'TBMS';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<MadshiftaParameters> loadMadshiftaState (Steinberg::IBStream* stream)
{
	if (!stream)
		return {};

	MadshiftaParameters result;
	if (loadVst2State<MadshiftaParam, stateID> (*stream, result, asIndex (MadshiftaParam::Bypass)))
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
bool saveMadshiftaState (const MadshiftaParameters& parameter, Steinberg::IBStream* stream)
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
