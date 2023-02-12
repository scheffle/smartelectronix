#include "MadshiftaAlgo.h"

#include "public.sdk/source/vst/utility/audiobuffers.h"
#include "public.sdk/source/vst/utility/processdataslicer.h"
#include "public.sdk/source/vst/utility/sampleaccurate.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstevents.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
struct MadshiftaProcessor final : AudioEffect
{
	MadshiftaProcessor ()
	{
		setControllerClass (MadshiftaControllerUID);
		for (auto index = 0u; index < parameter.size (); ++index)
			parameter[index].setValue (madshiftaParameterDescriptions[index].defaultNormalized);
	}

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		tresult result = AudioEffect::initialize (context);
		if (result != kResultOk)
			return result;
		addAudioInput (u"Stereo In", Vst::SpeakerArr::kStereo);
		addAudioOutput (u"Stereo Out", Vst::SpeakerArr::kStereo);
		addEventInput (u"Event Input", 1);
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
				floatAlgo = std::make_unique<MadshiftaAlgoFloat> (parameter);
			floatAlgo->setupProcess (newSetup.sampleRate, newSetup.maxSamplesPerBlock);
		}
		else
		{
			floatAlgo.reset ();
			if (!doubleAlgo)
				doubleAlgo = std::make_unique<MadshiftaAlgoDouble> (parameter);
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
		if (auto params = loadMadshiftaState (state))
		{
			parameter = *params;
			return kResultTrue;
		}
		return kInternalError;
	}
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override
	{
		if (saveMadshiftaState (parameter, state))
			return kResultTrue;
		return kInternalError;
	}

	void setParameter (ParamID param, ParamValue value)
	{
		switch (static_cast<MadshiftaParam> (param))
		{
			case MadshiftaParam::Cutoff:
			{
				value = std::clamp (value, 0.01, 0.99);
				break;
			}
			case MadshiftaParam::Resonance:
			{
				value = std::clamp (value, 0., 0.98);
				break;
			}
		}
		parameter[param].setValue (value);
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
					setParameter (paramQueue->getParameterId (), value);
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
		typename Algo::Buffer inputs;
		typename Algo::Buffer outputs;

		if (parameter[MadshiftaParam::Bypass] > 0.5)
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
			if (data.inputEvents)
			{
				auto numEvents = data.inputEvents->getEventCount ();
				for (auto i = 0; i < numEvents; ++i)
				{
					Event event;
					if (data.inputEvents->getEvent (i, event) != kResultTrue)
						continue;
					if (event.type == Event::EventTypes::kNoteOnEvent)
					{
						algo->noteOn (event.noteOn.pitch);
					}
					else if (event.type == Event::EventTypes::kNoteOffEvent)
					{
						algo->noteOff (event.noteOn.pitch);
					}
					else if (event.type == Event::EventTypes::kScaleEvent)
					{
						parameter[MadshiftaParam::Root].setValue (event.scale.root / 127.);
						if (data.outputParameterChanges)
						{
							int32 index = 0;
							if (auto queue = data.outputParameterChanges->addParameterData (
							        asIndex (MadshiftaParam::Root), index))
							{
								index = 0;
								queue->addPoint (0, parameter[MadshiftaParam::Root].getValue (),
								                 index);
							}
						}
					}
				}
			}
			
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

	std::unique_ptr<MadshiftaAlgoFloat> floatAlgo;
	std::unique_ptr<MadshiftaAlgoDouble> doubleAlgo;
	MadshiftaParameters parameter {{}};
};

//------------------------------------------------------------------------
FUnknown* createMadshiftaProcessor (void*)
{
	auto instance = new MadshiftaProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
