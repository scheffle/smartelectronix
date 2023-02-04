/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#include "../vst3/parameter.h"

#include "ASupaPhaserCommon.h"
#include "public.sdk/source/vst/vsteditcontroller.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VST3;

//------------------------------------------------------------------------
struct SupaPhaserController final : public EditControllerEx1
{
	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		auto result = EditControllerEx1::initialize (context);
		if (result != kResultTrue)
			return result;

		createParameters ();

		return kResultTrue;
	}
	tresult PLUGIN_API terminate () override { return EditControllerEx1::terminate (); }

	void createParameters ()
	{
		for (auto pid = 0; pid < asIndex (SupaPhaserParam::Count); ++pid)
		{
			auto param = new VST3::Parameter (pid, parameterDescriptions[pid]);
			parameters.addParameter (param);
		}
	}
};

//------------------------------------------------------------------------
FUnknown* createSupaPhaserController (void*)
{
	auto instance = new SupaPhaserController ();
	return instance->unknownCast ();
}

} // SmartElectronix
