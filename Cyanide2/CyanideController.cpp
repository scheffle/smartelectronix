#include "../vst3/parameter.h"
#include "CyanideCommon.h"
#include "Preview.h"
#include "ShaperView.h"
#include "vstgui/lib/iviewlistener.h"
#include "vstgui/plugin-bindings/vst3editor.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "base/source/fstreamer.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VST3;
using namespace VSTGUI;

//------------------------------------------------------------------------
struct CyanideController final : EditControllerEx1, VST3EditorDelegate, ViewListenerAdapter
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
		if (auto params = loadCyanideState (state))
		{
			for (auto i = 0; i < asIndex (CyanideParam::Count); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->first.at (i).getValue ());
			}
			dataSet = std::move (params->second);
			return kResultTrue;
		}
		return kInternalError;
	}

	void createParameters ()
	{
		for (auto pid = 0; pid < asIndex (CyanideParam::Count); ++pid)
		{
			auto param = new Parameter (pid, cyanideParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		parameters.getParameter (asIndex (CyanideParam::Bypass))->getInfo ().flags |=
		    Vst::ParameterInfo::kIsBypass;
	}

	IPlugView* createView (FIDString name) override
	{
		return new VSTGUI::VST3Editor (this, "Cyanide", "Cyanide.uidesc");
	}

	CView* createCustomView (UTF8StringPtr name, const UIAttributes& attributes,
	                         const IUIDescription* description, VST3Editor* editor) override
	{
		if (name == std::string_view ("ShaperView"))
		{
			auto view = new ShaperView (dataSet, [this] () {
				if (auto message = allocateMessage ())
				{
					fillMessageWithDataSet (*message, dataSet);
					sendMessage (message);
					message->release ();
				}
				for (auto& preview : previewViews)
					preview->dataSetChanged (dataSet);
			});
			if (auto bitmap = description->getBitmap ("shaper_handle"))
				view->setHandle (bitmap);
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
		view->unregisterViewListener (this);
	}

	SplinePointDataSet dataSet;
	std::vector<CPreview*> previewViews;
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
std::optional<std::pair<CyanideParameters, SplinePointDataSet>> loadCyanideState (
    Steinberg::IBStream* stream)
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
		p.setValue (value);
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
		s.writeDouble (p.getValue ());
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
