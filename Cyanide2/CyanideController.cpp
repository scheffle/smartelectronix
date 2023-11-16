#include "CyanideAlgo.h"
#include "Preview.h"
#include "ShaperView.h"
#include "base/source/fstreamer.h"
#include "public.sdk/source/vst/utility/stringconvert.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vst3utils/parameter.h"
#include "vst3utils/string_conversion.h"
#include "vstgui/lib/iviewlistener.h"
#include "vstgui/plugin-bindings/vst3editor.h"
#include "base/source/timer.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VSTGUI;

//------------------------------------------------------------------------
enum class CyanideUIParam
{
	Reset,
	Guides,
	Zoom,

	enum_end,
};

//------------------------------------------------------------------------
inline constexpr ParamID asIndex (CyanideUIParam param) { return static_cast<ParamID> (param); }

static const constexpr std::array<double, 9> zoomFactors = {1.,	  1.25, 1.5,  1.75, 2.,
															2.25, 2.5,	2.75, 3.};
static const constexpr std::array<const char16_t*, 9> zoomFactorStrings = {
	u"100 %", u"125 %", u"150 %", u"175 %", u"200 %", u"225 %", u"250 %", u"275 %", u"300 %"};

//------------------------------------------------------------------------
static constexpr std::array<vst3utils::param::description, asIndex (CyanideUIParam::enum_end)>
	cyanideUIParameterDescriptions = {{
		{steps_description (u"Reset", 0., steps_functions<1> ())}, //
		{steps_description (u"Show Guides", 0., steps_functions<1> ())},
		{list_description (u"Zoom", 0., zoomFactorStrings)},
	}};

//------------------------------------------------------------------------
struct CyanideController final : EditControllerEx1,
								 VST3EditorDelegate,
								 ViewListenerAdapter
{
	using Parameter = vst3utils::parameter;

	static constexpr int32_t UIParamOffset = 10000;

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
		if (auto params = loadCyanideState (state))
		{
			for (auto i = 0; i < CyanideParameters::count (); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->first.at (i).get ());
			}
			dataSet = std::move (params->second);
			return kResultTrue;
		}
		return kInternalError;
	}

	static constexpr int32 stateID = 'cync';
	static constexpr int32 stateVersion = 1;

	tresult PLUGIN_API setState (IBStream* state) override
	{
		IBStreamer s (state, kLittleEndian);
		int32 value;
		if (!s.readInt32 (value) || value != stateID)
			return kResultFalse;
		if (!s.readInt32 (value) || value > stateVersion)
			return kResultFalse; // from future build???
		if (!s.readInt32 (value))
			return kResultFalse;
		for (auto index = 0; index < value; ++index)
		{
			int32 pId;
			if (!s.readInt32 (pId))
				return kResultFalse;
			double plain;
			if (!s.readDouble (plain))
				return kResultFalse;
			if (auto param = uiParameters.getParameter (pId))
			{
				auto norm = param->toNormalized (plain);
				param->setNormalized (norm);
			}
		}
		return kResultTrue;
	}

	tresult PLUGIN_API getState (IBStream* state) override
	{
		IBStreamer s (state, kLittleEndian);
		s.writeInt32 (stateID);
		s.writeInt32 (stateVersion);
		s.writeInt32 (uiParameters.getParameterCount ());
		for (auto index = 0; index < uiParameters.getParameterCount (); ++index)
		{
			auto param = uiParameters.getParameterByIndex (index);
			auto plain = param->toPlain (param->getNormalized ());
			s.writeInt32 (param->getInfo ().id);
			s.writeDouble (plain);
		}
		return kResultTrue;
	}

	Vst::Parameter* getParameterObject (ParamID tag) override
	{
		if (auto param = EditControllerEx1::getParameterObject (tag))
			return param;
		return uiParameters.getParameter (tag);
	}

	tresult beginEdit (ParamID tag) override
	{
		if (tag >= asIndex (CyanideParam::enum_end))
			return kResultFalse;
		return EditControllerEx1::beginEdit (tag);
	}

	tresult performEdit (ParamID tag, ParamValue valueNormalized) override
	{
		if (tag >= asIndex (CyanideParam::enum_end))
			return kResultFalse;
		return EditControllerEx1::performEdit (tag, valueNormalized);
	}

	tresult endEdit (ParamID tag) override
	{
		if (tag >= asIndex (CyanideParam::enum_end))
			return kResultFalse;
		return EditControllerEx1::endEdit (tag);
	}

	void createParameters ()
	{
		for (auto pid = 0; pid < CyanideParameters::count (); ++pid)
		{
			auto param = new Parameter (pid, cyanideParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		parameters.getParameter (asIndex (CyanideParam::Bypass))->getInfo ().flags |=
			Vst::ParameterInfo::kIsBypass;

		auto fiftyFiftyDisplay = [] (const auto& param, auto norm, String128 outString) {
			auto rhs = static_cast<int32_t> (norm * 100.);
			auto lhs = 100 - rhs;
			auto str = std::to_string (lhs) + "/" + std::to_string (rhs);
			vst3utils::copy_ascii_to_utf16 (str, outString,
											outString + sizeof (String128) / sizeof (tchar));
		};

		auto norm2db = [] (const auto& param, auto norm) -> ParamValue {
			return CyanideAlgoDouble::gainToDB (norm);
		};

		if (auto param =
				static_cast<Parameter*> (parameters.getParameter (asIndex (CyanideParam::PreGain))))
		{
			param->set_custom_to_plain_func (norm2db);
		}
		if (auto param = static_cast<Parameter*> (
				parameters.getParameter (asIndex (CyanideParam::PostGain))))
		{
			param->set_custom_to_plain_func (norm2db);
		}
		if (auto param =
				static_cast<Parameter*> (parameters.getParameter (asIndex (CyanideParam::DryWet))))
		{
			param->set_custom_to_string_func (fiftyFiftyDisplay);
		}
		if (auto param =
				static_cast<Parameter*> (parameters.getParameter (asIndex (CyanideParam::PreType))))
		{
			param->set_custom_to_string_func (fiftyFiftyDisplay);
		}
		if (auto param = static_cast<Parameter*> (
				parameters.getParameter (asIndex (CyanideParam::PostType))))
		{
			param->set_custom_to_string_func (fiftyFiftyDisplay);
		}
		if (auto param = static_cast<Parameter*> (
				parameters.getParameter (asIndex (CyanideParam::PreFilter))))
		{
			param->set_custom_to_plain_func ([] (const auto&, ParamValue norm) {
				return CyanideAlgoDouble::ButterXOver::calcFreq (norm, 44100.);
			});
		}
		if (auto param = static_cast<Parameter*> (
				parameters.getParameter (asIndex (CyanideParam::PostFilter))))
		{
			param->set_custom_to_plain_func ([] (const auto&, ParamValue norm) {
				return CyanideAlgoDouble::ButterXOver::calcFreq (norm, 44100.);
			});
		}

		for (auto pid = 0; pid < asIndex (CyanideUIParam::enum_end); ++pid)
		{
			auto param = new Parameter (pid + UIParamOffset, cyanideUIParameterDescriptions[pid]);
			uiParameters.addParameter (param);
		}
		if (auto param = static_cast<Parameter*> (
				uiParameters.getParameter (asIndex (CyanideUIParam::Reset) + UIParamOffset)))
		{
			param->add_listener ([&] (auto&, auto value) {
				if (value > 0.5)
				{
					dataSet.reset ();
					forAllShaperViews ([] (auto&& v) { v->reset (); });
					forAllPreviews ([&] (auto&& v) { v->dataSetChanged (dataSet); });
					sendDataSet ();
					setDirty (true);
				}
			});
		}
		if (auto param = getGuidesParameter ())
		{
			param->add_listener ([&] (auto&, auto value) {
				forAllShaperViews ([&] (auto&& v) { v->setGuides (value > 0.5); });
			});
		}
		if (auto param = getZoomParameter ())
		{
			param->add_listener ([this] (auto&, auto) { setZoomFromParameter (); });
		}
	}

	void sendDataSet ()
	{
		if (auto message = allocateMessage ())
		{
			fillMessageWithDataSet (*message, dataSet);
			sendMessage (message);
			message->release ();
		}
	}

	Parameter* getGuidesParameter () const
	{
		return static_cast<Parameter*> (
			uiParameters.getParameter (asIndex (CyanideUIParam::Guides) + UIParamOffset));
	}

	Parameter* getZoomParameter () const
	{
		return static_cast<Parameter*> (
			uiParameters.getParameter (asIndex (CyanideUIParam::Zoom) + UIParamOffset));
	}

	void setZoomFromParameter ()
	{
		if (auto param = getZoomParameter ())
		{
			auto zoomIndex = static_cast<size_t> (param->toPlain (param->getNormalized ()));
			if (zoomIndex < zoomFactors.size ())
			{
				std::for_each (editors.begin (), editors.end (),
							   [&] (auto& e) { e->setZoomFactor (zoomFactors[zoomIndex]); });
			}
		}
	}

	void onZoomChanged (VST3Editor* editor, double newZoom) override
	{
		// zoom was changed through the context menu. update our parameter accordingly
		if (auto param = getZoomParameter ())
		{
			auto it = std::find (zoomFactors.begin (), zoomFactors.end (), newZoom);
			if (it != zoomFactors.end ())
			{
				auto plain = std::distance (zoomFactors.begin (), it);
				param->setNormalized (param->toNormalized (plain));
			}
		}
	}

	IPlugView* createView (FIDString name) override
	{
		auto editor = new VST3Editor (this, "Cyanide", "Cyanide.uidesc");
		editor->setAllowedZoomFactors ({zoomFactors.begin (), zoomFactors.end ()});
		editors.emplace_back (editor);
		setZoomFromParameter ();
		return editor;
	}

	void editorDestroyed (EditorView* view) override
	{
		auto editor = static_cast<VST3Editor*> (view);
		auto it = std::find (editors.begin (), editors.end (), editor);
		if (it != editors.end ())
			editors.erase (it);
	}

	bool isPrivateParameter (const ParamID paramID) override { return paramID >= UIParamOffset; }

	int64_t lastDataSetChangedTime {};

	void onDataSetChanged ()
	{
		auto timeNow = SystemTime::getTicks64 ();
		if (SystemTime::getTicksDuration (lastDataSetChangedTime, timeNow) > 33)
		{
			sendDataSet ();
			forAllPreviews ([&] (auto&& v) { v->dataSetChanged (dataSet); });
			setDirty (true);
			lastDataSetChangedTime = timeNow;
		}
	}

	CView* createCustomView (UTF8StringPtr name, const UIAttributes& attributes,
							 const IUIDescription* description, VST3Editor* editor) override
	{
		if (name == std::string_view ("ShaperView"))
		{
			auto view = new ShaperView (dataSet, [this] () { onDataSetChanged (); });
			if (auto bitmap = description->getBitmap ("shaper_handle"))
				view->setHandle (bitmap);
			shaperViews.emplace_back (view);
			view->registerViewListener (this);
			if (auto param = getGuidesParameter ())
				view->setGuides (param->getPlain ());
			return view;
		}
		if (name == std::string_view ("Preview"))
		{
			auto preview = new CPreview ();
			preview->registerViewListener (this);
			previewViews.emplace_back (preview);
			preview->dataSetChanged (dataSet);
			return preview;
		}
		return nullptr;
	}
	void viewWillDelete (CView* view) override
	{
		auto it = std::find (previewViews.begin (), previewViews.end (), view);
		if (it != previewViews.end ())
			previewViews.erase (it);
		else
		{
			auto it2 = std::find (shaperViews.begin (), shaperViews.end (), view);
			if (it2 != shaperViews.end ())
				shaperViews.erase (it2);
		}
		view->unregisterViewListener (this);
	}

	template<typename Proc>
	void forAllShaperViews (Proc proc)
	{
		std::for_each (shaperViews.begin (), shaperViews.end (), proc);
	}

	template<typename Proc>
	void forAllPreviews (Proc proc)
	{
		std::for_each (previewViews.begin (), previewViews.end (), proc);
	}

	ParameterContainer uiParameters;

	SplinePointDataSet dataSet;
	std::vector<CPreview*> previewViews;
	std::vector<ShaperView*> shaperViews;
	std::vector<VST3Editor*> editors;
};

//------------------------------------------------------------------------
FUnknown* createCyanideController (void*)
{
	auto instance = new CyanideController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'cyan';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<std::pair<CyanideParameters, SplinePointDataSet>>
	loadCyanideState (Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	int32 id;
	if (!s.readInt32 (id) || id != stateID)
		return {};
	int32 version;
	if (!s.readInt32 (version) || version > stateVersion) // future build?
		return {};
	int32 numParams;
	if (!s.readInt32 (numParams))
		return {};
	CyanideParameters parameters;
	for (auto& p : parameters)
	{
		double value;
		if (!s.readDouble (value))
			return {};
		p.set (value);
	}
	SplinePointDataSet data;
	if (!s.readInt32 (data.numPoints))
		return {};
	for (auto& point : data.points)
	{
		if (!s.readDouble (point.x))
			return {};
		if (!s.readDouble (point.y))
			return {};
	}
	return {{parameters, data}};
}

//------------------------------------------------------------------------
bool saveCyanideState (const CyanideParameters& parameter, const SplinePointDataSet& data,
					   Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	s.writeInt32 (stateID);
	s.writeInt32 (stateVersion);
	s.writeInt32u (static_cast<uint32> (parameter.size ()));
	for (const auto& p : parameter)
	{
		s.writeDouble (p.get ());
	}
	s.writeInt32 (data.numPoints);
	for (const auto& point : data.points)
	{
		s.writeDouble (point.x);
		s.writeDouble (point.y);
	}
	return true;
}

//------------------------------------------------------------------------
std::optional<SplinePointDataSet> dataSetFromMessage (Steinberg::Vst::IMessage& message)
{
	if (message.getMessageID () != std::string_view ("SplinePointDataSet"))
		return {};
	auto attributes = message.getAttributes ();
	if (!attributes)
		return {};
	int64 numPoints;
	if (attributes->getInt ("numPoints", numPoints) != kResultTrue)
		return {};
	SplinePointDataSet data;
	data.numPoints = static_cast<int32_t> (numPoints);
	for (auto i = 0; i < data.numPoints; ++i)
	{
		auto indexStr = std::to_string (i);
		auto xStr = indexStr + "x";
		auto yStr = indexStr + "y";
		auto xValue = data.points[i].x;
		auto yValue = data.points[i].y;
		if (attributes->getFloat (xStr.data (), data.points[i].x) != kResultTrue)
			return {};
		if (attributes->getFloat (yStr.data (), data.points[i].y) != kResultTrue)
			return {};
	}
	return {data};
}

//------------------------------------------------------------------------
bool fillMessageWithDataSet (Steinberg::Vst::IMessage& message, const SplinePointDataSet& data)
{
	message.setMessageID ("SplinePointDataSet");
	auto attributes = message.getAttributes ();
	if (!attributes)
		return false;
	attributes->setInt ("numPoints", data.numPoints);
	for (auto i = 0; i < data.numPoints; ++i)
	{
		auto indexStr = std::to_string (i);
		auto xStr = indexStr + "x";
		auto yStr = indexStr + "y";
		auto xValue = data.points[i].x;
		auto yValue = data.points[i].y;
		attributes->setFloat (xStr.data (), xValue);
		attributes->setFloat (yStr.data (), yValue);
	}
	return true;
}

//------------------------------------------------------------------------
} // SmartElectronix
