// common code to load the old vst2 state

#pragma once

#include "public.sdk/source/vst/utility/vst2persistence.h"
#include <stdexcept>

//------------------------------------------------------------------------
namespace SmartElectronix {

//------------------------------------------------------------------------
template<typename ParamID, int32_t vst2Id, typename Parameters>
bool loadVst2State (Steinberg::IBStream& stream, Parameters& result, uint32_t numParams)
{
	Steinberg::int64 startPos;
	if (stream.tell (&startPos) != Steinberg::kResultTrue)
		return false;
	auto revertStream = [&] () -> bool {
		stream.seek (startPos, Steinberg::IBStream::kIBSeekSet);
		return false;
	};
	if (auto vst2State = VST3::tryVst2StateLoad (stream, {vst2Id}))
	{
		if (vst2State->programs.empty () ||
			vst2State->programs[vst2State->currentProgram].values.empty ())
			return revertStream (); // unknown vst2 state
		result[ParamID::Bypass] = vst2State->isBypassed ? 1. : 0.;
		uint32_t pId = 0u;
		for (auto& value : vst2State->programs[vst2State->currentProgram].values)
		{
			if (pId >= numParams)
				return revertStream (); // unknown vst2 state
			result[pId] = value;
			++pId;
		}
		return true; // success
	}
	return revertStream ();
}

//------------------------------------------------------------------------
} // SmartElectronix
