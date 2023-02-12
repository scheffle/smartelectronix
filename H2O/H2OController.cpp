
#include "../vst3/parameter.h"

#include "H2OCommon.h"
#include "vstgui/lib/controls/ctextlabel.h"
#include "vstgui/lib/iviewlistener.h"
#include "vstgui/plugin-bindings/vst3editor.h"
#include "vstgui/uidescription/uiattributes.h"
#include "public.sdk/source/vst/utility/stringconvert.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "base/source/fstreamer.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VST3;
using namespace VSTGUI;

//------------------------------------------------------------------------
struct H2OController final : EditControllerEx1, VST3EditorDelegate, ViewListenerAdapter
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
		if (auto params = loadH2OState (state))
		{
			for (auto i = 0; i < asIndex (H2OParam::Count); ++i)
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
		for (auto pid = 0; pid < asIndex (H2OParam::Count); ++pid)
		{
			auto param = new Parameter (pid, h2oParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		parameters.getParameter (asIndex (H2OParam::Bypass))->getInfo ().flags |=
		    Vst::ParameterInfo::kIsBypass;

		auto param =
		    static_cast<Parameter*> (parameters.getParameter (asIndex (H2OParam::PostAmp)));
		assert (param);
		param->setCustomToPlainFunc (
		    [] (const Parameter& param, Vst::ParamValue norm) { return 20. * std::log10 (norm); });
		param = static_cast<Parameter*> (parameters.getParameter (asIndex (H2OParam::PreAmp)));
		assert (param);
		param->setCustomToPlainFunc (
		    [] (const Parameter& param, Vst::ParamValue norm) { return 20. * std::log10 (norm); });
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
				auto utf8Str = StringConvert::convert (string);
				for (auto& pd : parameterDisplay)
					pd->setText (utf8Str.data ());
			}
		}
		return EditControllerEx1::setParamNormalized (tag, value);
	}

	IPlugView* createView (FIDString name) override
	{
		return new VSTGUI::VST3Editor (this, "H2O", "H2O.uidesc");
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
};

//------------------------------------------------------------------------
FUnknown* createH2OController (void*)
{
	auto instance = new H2OController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'h2o ';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<H2OParameters> loadH2OState (Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	int32 id;
	if (!s.readInt32 (id) || id != stateID)
		return {};
	int32 version;
	if (!s.readInt32 (version) || version > stateVersion) // future build?
		return {};
	H2OParameters result;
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
bool saveH2OState (const H2OParameters& parameter, Steinberg::IBStream* stream)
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
