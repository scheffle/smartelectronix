
#include "H2OCommon.h"
#include "../vst3/loadvst2state.h"
#include "public.sdk/source/vst/utility/stringconvert.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "public.sdk/source/vst/vsthelpers.h"
#include "vst3utils/byteorder_stream.h"
#include "vst3utils/parameter.h"
#include "vst3utils/string_conversion.h"
#include "vstgui/lib/controls/ctextlabel.h"
#include "vstgui/lib/iviewlistener.h"
#include "vstgui/plugin-bindings/vst3editor.h"
#include "vstgui/uidescription/uiattributes.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VSTGUI;

//------------------------------------------------------------------------
struct H2OController final : EditControllerEx1,
							 VST3EditorDelegate,
							 ViewListenerAdapter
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
		if (auto params = loadH2OState (state))
		{
			for (auto i = 0; i < H2OParameters::count (); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->at (i));
			}
			return kResultTrue;
		}
		return kInternalError;
	}

	static constexpr int32 stateID = 'h2o ';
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
		for (auto pid = 0u; pid < H2OParameters::count (); ++pid)
		{
			auto param = new Parameter (pid, h2oParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		if (auto param = parameters.getParameter (asIndex (H2OParam::Bypass)))
			param->getInfo ().flags |= Vst::ParameterInfo::kIsBypass;
	}

	tresult PLUGIN_API setParamNormalized (ParamID tag, ParamValue value) override
	{
		if (!parameterDisplay.empty ())
		{
			if (auto param = getParameterObject (tag))
			{
				std::u16string string;
				string.resize (128);
				param->toString (param->getNormalized (), string.data ());
				string = param->getInfo ().title + std::u16string (u": ") + string;
				auto asciiStr = vst3utils::copy_utf16_to_ascii (string);
				for (auto& pd : parameterDisplay)
					pd->setText (asciiStr.data ());
			}
		}
		return EditControllerEx1::setParamNormalized (tag, value);
	}

	void onZoomChanged (VST3Editor* editor, double newZoom) override { editorZoomFactor = newZoom; }

	IPlugView* createView (FIDString name) override
	{
#if VSTGUI_NEWER_THAN(4, 13)
		using EditorClass = AspectRatioVST3Editor;
#else
		using EditorClass = VST3Editor;
#endif
		auto editor = new EditorClass (this, "H2O", "H2O.uidesc");
		editor->setZoomFactor (editorZoomFactor);
		return editor;
	}

	CView* verifyView (CView* view, const UIAttributes& attributes,
					   const IUIDescription* description, VST3Editor* editor) override
	{
		if (auto customViewName = attributes.getAttributeValue (UIDescription::kCustomViewName))
		{
			if (*customViewName == "Parameter Display")
			{
				if (auto label = dynamic_cast<CTextLabel*> (view))
				{
					label->registerViewListener (this);
					parameterDisplay.emplace_back (label);
					label->setText ("");
				}
			}
		}
		return view;
	}

	void viewWillDelete (CView* view) override
	{
		auto it = std::find (parameterDisplay.begin (), parameterDisplay.end (), view);
		if (it != parameterDisplay.end ())
			parameterDisplay.erase (it);
		view->unregisterViewListener (this);
	}

	std::vector<CTextLabel*> parameterDisplay;
	double editorZoomFactor {1.};
};

//------------------------------------------------------------------------
FUnknown* createH2OController (void*)
{
	auto instance = new H2OController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'H2OF';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<H2OParameters> loadH2OState (Steinberg::IBStream* stream)
{
	if (!stream)
		return {};

	H2OParameters result;
	if (loadVst2State<H2OParam, stateID> (*stream, result, asIndex (H2OParam::Bypass)))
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
			s >> p;
		}
		return {result};
	}
	catch (const io_error& error)
	{
		return {};
	}
}

//------------------------------------------------------------------------
bool saveH2OState (const H2OParameters& parameter, Steinberg::IBStream* stream)
{
	using namespace vst3utils;
	try
	{
		auto s = make_byte_order_stream<byte_order::little_endian, true> (stream);
		s << stateID;
		s << stateVersion;
		for (const auto& p : parameter)
		{
			s << p;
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
