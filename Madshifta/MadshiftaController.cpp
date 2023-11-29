
#include "MadshiftaCommon.h"
#include "../vst3/loadvst2state.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "public.sdk/source/vst/vsthelpers.h"
#include "vst3utils/byteorder_stream.h"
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
		using namespace vst3utils;
		try
		{
			auto s = make_byte_order_stream<byte_order::little_endian, true> (state);
			int32 value;
			s >> value;
			if (value != stateID)
				return kResultFalse;
			s >> value;
			if (value > stateVersion)
				return kResultFalse; // from future build???
			if (Helpers::isProjectState (state) == kResultTrue)
			{
				s >> editorZoomFactor;
			}
			return kResultTrue;
		}
		catch (const io_error& error)
		{
			return kResultFalse;
		}
	}

	tresult PLUGIN_API getState (IBStream* state) override
	{
		using namespace vst3utils;
		try
		{
			auto s = make_byte_order_stream<byte_order::little_endian, true> (state);
			s << stateID;
			s << stateVersion;
			s << editorZoomFactor;
			return kResultTrue;
		}
		catch (const io_error& error)
		{
			return kResultFalse;
		}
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

	using namespace vst3utils;
	try
	{
		auto s = make_byte_order_stream<byte_order::little_endian, true> (stream);
		int32 i32;
		s >> i32;
		if (i32 != stateID)
			return {};
		s >> i32;
		if (i32 > stateVersion)
			return {};
		for (auto& p : result)
		{
			double value;
			s >> value;
			p.set (value);
		}
		return {result};
	}
	catch (const io_error& error)
	{
		return {};
	}
}

//------------------------------------------------------------------------
bool saveMadshiftaState (const MadshiftaParameters& parameter, Steinberg::IBStream* stream)
{
	using namespace vst3utils;
	try
	{
		auto s = make_byte_order_stream<byte_order::little_endian, true> (stream);
		s << stateID;
		s << stateVersion;
		for (const auto& p : parameter)
		{
			s << p.get ();
		}
		return true;
	}
	catch (const io_error& error)
	{
		return false;
	}
}

//------------------------------------------------------------------------
} // SmartElectronix
