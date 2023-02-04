/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#include "ASupaPhaserAlgo.h"

#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
struct SupaPhaserProcessor final : AudioEffect
{
	SupaPhaserProcessor ()
	{
		setControllerClass (SupaPhaserControllerUID);
		for (auto index = 0u; index < parameter.size(); ++index)
			parameter.set (index, parameterDescriptions[index].defaultNormalized);
	}

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		tresult result = AudioEffect::initialize (context);
		if (result != kResultOk)
			return result;
		addAudioInput (STR16 ("Stereo In"), Vst::SpeakerArr::kStereo);
		addAudioOutput (STR16 ("Stereo Out"), Vst::SpeakerArr::kStereo);
		return kResultOk;
	}
	tresult PLUGIN_API terminate () override { return AudioEffect::terminate (); }
	tresult PLUGIN_API setActive (TBool state) override { return AudioEffect::setActive (state); }
	tresult PLUGIN_API setupProcessing (ProcessSetup& newSetup) override
	{
		AudioEffect::setupProcessing (newSetup);
		if (newSetup.symbolicSampleSize == SymbolicSampleSizes::kSample32)
		{
			doubleAlgo.reset ();
			if (!floatAlgo)
				floatAlgo = std::make_unique<SupaPhaserAlgoFloat> (parameter);
			floatAlgo->setupProcess (newSetup.sampleRate, newSetup.maxSamplesPerBlock);
		}
		else
		{
			floatAlgo.reset ();
			if (!doubleAlgo)
				doubleAlgo = std::make_unique<SupaPhaserAlgoDouble> (parameter);
			doubleAlgo->setupProcess (newSetup.sampleRate, newSetup.maxSamplesPerBlock);
		}
		return kResultOk;
	}
	tresult PLUGIN_API setBusArrangements (SpeakerArrangement* inputs, int32 numIns,
	                                       SpeakerArrangement* outputs, int32 numOuts) override
	{
		if (numIns != numOuts || numIns != 1)
			return kResultFalse;
		if (inputs[0] != outputs[0] || inputs[0] != Vst::SpeakerArr::kStereo)
			return kResultFalse;
		return kResultTrue;
	}
	tresult PLUGIN_API canProcessSampleSize (int32 symbolicSampleSize) override
	{
		return kResultTrue;
	}
	tresult PLUGIN_API setState (Steinberg::IBStream* state) override { return kNotImplemented; }
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override { return kNotImplemented; }
	tresult PLUGIN_API process (Steinberg::Vst::ProcessData& data) override
	{
		if (data.inputParameterChanges)
		{
			int32 numParamsChanged = data.inputParameterChanges->getParameterCount ();
			for (int32 index = 0; index < numParamsChanged; index++)
			{
				if (auto* paramQueue = data.inputParameterChanges->getParameterData (index))
				{
					Vst::ParamValue value;
					int32 sampleOffset;
					int32 numPoints = paramQueue->getPointCount ();
					if (paramQueue->getPoint (numPoints - 1, sampleOffset, value) == kResultTrue)
						parameter.set (paramQueue->getParameterId (), value);
				}
			}
		}

		if (data.numSamples <= 0)
			return kResultTrue;

		if (floatAlgo)
		{
			SupaPhaserAlgoFloat::StereoBuffer inputs;
			SupaPhaserAlgoFloat::StereoBuffer outputs;

			auto& ins = data.inputs[0];
			inputs[0] = ins.channelBuffers32[0];
			inputs[1] = ins.channelBuffers32[1];
			auto& outs = data.outputs[0];
			outputs[0] = outs.channelBuffers32[0];
			outputs[1] = outs.channelBuffers32[1];

			floatAlgo->process (inputs, outputs, data.numSamples);
		}
		else if (doubleAlgo)
		{
			SupaPhaserAlgoDouble::StereoBuffer inputs;
			SupaPhaserAlgoDouble::StereoBuffer outputs;

			auto& ins = data.inputs[0];
			inputs[0] = ins.channelBuffers64[0];
			inputs[1] = ins.channelBuffers64[1];
			auto& outs = data.outputs[0];
			outputs[0] = outs.channelBuffers64[0];
			outputs[1] = outs.channelBuffers64[1];
			doubleAlgo->process (inputs, outputs, data.numSamples);
		}

		return kResultTrue;
	}

	std::unique_ptr<SupaPhaserAlgoFloat> floatAlgo;
	std::unique_ptr<SupaPhaserAlgoDouble> doubleAlgo;

	ParameterArray parameter;
};

//------------------------------------------------------------------------
FUnknown* createSupaPhaserProcessor (void*)
{
	auto instance = new SupaPhaserProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
