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
bool saveSupaPhaserState (const SupaPhaserParameters& parameter, Steinberg::IBStream* stream)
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
