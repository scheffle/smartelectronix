/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#include "../vst3/parameter.h"

#include "MultiStateButton.h"
#include "SupaPhaserCommon.h"
#include "vstgui/plugin-bindings/vst3editor.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "base/source/fstreamer.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VST3;

//------------------------------------------------------------------------
struct SupaPhaserController final : public EditControllerEx1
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
		if (auto params = loadSupaPhaserState (state))
		{
			for (auto i = 0; i < asIndex (SupaPhaserParam::Count); ++i)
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
		for (auto pid = 0; pid < asIndex (SupaPhaserParam::Count); ++pid)
		{
			auto param = new Parameter (pid, supaPhaserParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		parameters.getParameter (asIndex (SupaPhaserParam::Bypass))->getInfo ().flags |=
		    Vst::ParameterInfo::kIsBypass;
		auto param =
		    static_cast<Parameter*> (parameters.getParameter (asIndex (SupaPhaserParam::Freq)));
		assert (param);
		param->setCustomToPlainFunc ([&] (const Parameter& param, Vst::ParamValue norm) {
			auto extendParam = parameters.getParameter (asIndex (SupaPhaserParam::Extend));
			auto extend = extendParam->toPlain (extendParam->getNormalized ());
			return ScaleFreq (norm, 4., extend ? 10. : 2.);
		});
		param =
		    static_cast<Parameter*> (parameters.getParameter (asIndex (SupaPhaserParam::Extend)));
		assert (param);
		param->addListener ([&] (Parameter&, ParamValue) {
			parameters.getParameter (asIndex (SupaPhaserParam::Freq))->changed ();
			componentHandler->restartComponent (RestartFlags::kParamValuesChanged);
		});
	}
	IPlugView* createView (FIDString name) override
	{
		static VSTGUI::MultiStateButtonCreator gMultiStateButtonCreator;

		return new VSTGUI::VST3Editor (this, "SupaPhaser", "SupaPhaser.uidesc");
	}
};

//------------------------------------------------------------------------
FUnknown* createSupaPhaserController (void*)
{
	auto instance = new SupaPhaserController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'spsi';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<SupaPhaserParameters> loadSupaPhaserState (Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	int32 id;
	if (!s.readInt32 (id) || id != stateID)
		return {};
	int32 version;
	if (!s.readInt32 (version) || version > stateVersion) // future build?
		return {};
	SupaPhaserParameters result;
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
bool saveSupaPhaserState (const SupaPhaserParameters& parameter, Steinberg::IBStream* stream)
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
