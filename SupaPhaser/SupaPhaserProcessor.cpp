/* This file is part of bram-smartelectronix plug-in collection.
bram-smartelectronix plug-in collection is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the Free Software Foundation,
either version 3 of the License, or (at your option) any later version. Foobar is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
details. You should have received a copy of the GNU General Public License along with Foobar. If
not, see <https://www.gnu.org/licenses/>. */

#include "SupaPhaserAlgo.h"

#include "public.sdk/source/vst/utility/audiobuffers.h"
#include "public.sdk/source/vst/utility/processdataslicer.h"
#include "public.sdk/source/vst/utility/sampleaccurate.h"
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
		for (auto index = 0u; index < parameter.size (); ++index)
			parameter[index].setValue (supaPhaserParameterDescriptions[index].defaultNormalized);
	}

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		tresult result = AudioEffect::initialize (context);
		if (result != kResultOk)
			return result;
		addAudioInput (u"Stereo In", Vst::SpeakerArr::kStereo);
		addAudioOutput (u"Stereo Out", Vst::SpeakerArr::kStereo);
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
	tresult PLUGIN_API setState (Steinberg::IBStream* state) override
	{
		if (auto params = loadSupaPhaserState (state))
		{
			parameter = *params;
			return kResultTrue;
		}
		return kInternalError;
	}
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override
	{
		if (saveSupaPhaserState (parameter, state))
			return kResultTrue;
		return kInternalError;
	}

	void handleParameterChanges (IParameterChanges* inputParameterChanges)
	{
		int32 numParamsChanged = inputParameterChanges->getParameterCount ();
		for (int32 index = 0; index < numParamsChanged; index++)
		{
			if (auto* paramQueue = inputParameterChanges->getParameterData (index))
			{
				Vst::ParamValue value;
				int32 sampleOffset;
				int32 numPoints = paramQueue->getPointCount ();
				if (paramQueue->getPoint (numPoints - 1, sampleOffset, value) == kResultTrue)
					parameter[paramQueue->getParameterId ()].setValue (value);
			}
		}
	}

	tresult PLUGIN_API process (Steinberg::Vst::ProcessData& data) override
	{
		if (data.inputParameterChanges)
			handleParameterChanges (data.inputParameterChanges);

		if (data.numSamples <= 0)
			return kResultTrue;

		if (floatAlgo)
		{
			process<SymbolicSampleSizes::kSample32> (floatAlgo.get (), data);
		}
		else if (doubleAlgo)
		{
			process<SymbolicSampleSizes::kSample64> (doubleAlgo.get (), data);
		}
		return kResultTrue;
	}

	template <SymbolicSampleSizes SampleSize, typename Algo>
	void process (Algo* algo, Steinberg::Vst::ProcessData& data)
	{
		using SampleType =
		    std::conditional_t<SampleSize == SymbolicSampleSizes::kSample32, float, double>;
		typename Algo::StereoBuffer inputs;
		typename Algo::StereoBuffer outputs;

		if (parameter[SupaPhaserParam::Bypass] > 0.5 || data.inputs[0].silenceFlags & 0x3)
		{
			for (auto& p : parameter)
				p.process ();

			auto& ins = data.inputs[0];
			inputs[0] = getChannelBuffers<SampleSize> (ins)[0];
			inputs[1] = getChannelBuffers<SampleSize> (ins)[1];
			auto& outs = data.outputs[0];
			outputs[0] = getChannelBuffers<SampleSize> (outs)[0];
			outputs[1] = getChannelBuffers<SampleSize> (outs)[1];
			for (auto index = 0; index < 2; ++index)
			{
				if (inputs[index] != outputs[index])
					memcpy (outputs[index], inputs[index], data.numSamples * sizeof (SampleType));
			}
			outs.silenceFlags = ins.silenceFlags;
		}
		else
		{
			ProcessDataSlicer slicer (8);
			slicer.process<SampleSize> (data, [&] (ProcessData& data) {
				for (auto& p : parameter)
					p.process ();
				auto& ins = data.inputs[0];
				inputs[0] = getChannelBuffers<SampleSize> (ins)[0];
				inputs[1] = getChannelBuffers<SampleSize> (ins)[1];
				auto& outs = data.outputs[0];
				outputs[0] = getChannelBuffers<SampleSize> (outs)[0];
				outputs[1] = getChannelBuffers<SampleSize> (outs)[1];
				algo->process (inputs, outputs, data.numSamples);
			});
		}
	}

	std::unique_ptr<SupaPhaserAlgoFloat> floatAlgo;
	std::unique_ptr<SupaPhaserAlgoDouble> doubleAlgo;

	SupaPhaserParameters parameter {{}};
};

//------------------------------------------------------------------------
FUnknown* createSupaPhaserProcessor (void*)
{
	auto instance = new SupaPhaserProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
