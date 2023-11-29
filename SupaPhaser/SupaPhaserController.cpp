/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#include "MultiStateButton.h"
#include "SupaPhaserCommon.h"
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
struct SupaPhaserController final : EditControllerEx1,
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
		if (auto params = loadSupaPhaserState (state))
		{
			for (auto i = 0; i < SupaPhaserParameters::count (); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->at (i).get ());
			}
			return kResultTrue;
		}
		return kInternalError;
	}

	static constexpr int32 stateID = 'suph';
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
		for (auto pid = 0; pid < SupaPhaserParameters::count (); ++pid)
		{
			auto param = new Parameter (pid, supaPhaserParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		if (auto param = parameters.getParameter (asIndex (SupaPhaserParam::Bypass)))
			param->getInfo ().flags |= Vst::ParameterInfo::kIsBypass;
		auto param =
			static_cast<Parameter*> (parameters.getParameter (asIndex (SupaPhaserParam::Freq)));
		assert (param);
		param->set_custom_to_plain_func ([&] (const Parameter& param, Vst::ParamValue norm) {
			auto extendParam = parameters.getParameter (asIndex (SupaPhaserParam::Extend));
			auto extend = extendParam->toPlain (extendParam->getNormalized ());
			return ScaleFreq (norm, 4., extend ? 10. : 2.);
		});
		param =
			static_cast<Parameter*> (parameters.getParameter (asIndex (SupaPhaserParam::Extend)));
		assert (param);
		param->add_listener ([&] (Parameter&, ParamValue) {
			parameters.getParameter (asIndex (SupaPhaserParam::Freq))->changed ();
			componentHandler->restartComponent (RestartFlags::kParamValuesChanged);
		});
	}

	void onZoomChanged (VST3Editor* editor, double newZoom) override { editorZoomFactor = newZoom; }

	IPlugView* createView (FIDString name) override
	{
		static VSTGUI::MultiStateButtonCreator gMultiStateButtonCreator;

#if VSTGUI_NEWER_THAN(4, 13)
		using EditorClass = AspectRatioVST3Editor;
#else
		using EditorClass = VST3Editor;
#endif

		auto editor = new EditorClass (this, "SupaPhaser", "SupaPhaser.uidesc");
		editor->setZoomFactor (editorZoomFactor);
		return editor;
	}

	double editorZoomFactor {1.};
};

//------------------------------------------------------------------------
FUnknown* createSupaPhaserController (void*)
{
	auto instance = new SupaPhaserController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'ASuP';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<SupaPhaserParameters> loadSupaPhaserState (Steinberg::IBStream* stream)
{
	if (!stream)
		return {};

	SupaPhaserParameters result;
	if (loadVst2State<SupaPhaserParam, stateID> (*stream, result,
												 asIndex (SupaPhaserParam::Bypass)))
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
bool saveSupaPhaserState (const SupaPhaserParameters& parameter, Steinberg::IBStream* stream)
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
