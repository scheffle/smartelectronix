#include "SupaTriggerAlgo.h"

#include "public.sdk/source/vst/utility/audiobuffers.h"
#include "public.sdk/source/vst/utility/processdataslicer.h"
#include "public.sdk/source/vst/utility/sampleaccurate.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
struct SupaTriggerProcessor final : AudioEffect
{
	SupaTriggerProcessor ()
	{
		setControllerClass (SupaTriggerControllerUID);
		for (auto index = 0u; index < parameter.size (); ++index)
			parameter[index].setValue (supaTriggaParameterDescriptions[index].defaultNormalized);

		processContextRequirements.needBarPositionMusic ()
		    .needProjectTimeMusic ()
		    .needTempo ()
		    .needTimeSignature ()
		    .needTransportState ();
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
				floatAlgo = std::make_unique<SupaTriggerAlgoFloat> (parameter);
			floatAlgo->setupProcess (newSetup.sampleRate, newSetup.maxSamplesPerBlock);
		}
		else
		{
			floatAlgo.reset ();
			if (!doubleAlgo)
				doubleAlgo = std::make_unique<SupaTriggerAlgoDouble> (parameter);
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
		if (auto params = loadSupaTriggerState (state))
		{
			parameter = *params;
			return kResultTrue;
		}
		return kInternalError;
	}
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override
	{
		if (saveSupaTriggerState (parameter, state))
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

		for (auto& p : parameter)
			p.process ();

		if (parameter[SupaTriggerParam::Bypass] > 0.5)
		{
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
			syncTimeInfo (data.processContext, algo->getTimeInfo ());

			auto& ins = data.inputs[0];
			inputs[0] = getChannelBuffers<SampleSize> (ins)[0];
			inputs[1] = getChannelBuffers<SampleSize> (ins)[1];
			auto& outs = data.outputs[0];
			outputs[0] = getChannelBuffers<SampleSize> (outs)[0];
			outputs[1] = getChannelBuffers<SampleSize> (outs)[1];
			algo->process (inputs, outputs, data.numSamples);
		}
	}

	void syncTimeInfo (ProcessContext* context, FFXTimeInfo& info)
	{
		if (!context)
		{
			info.isValid = false;
			return;
		}
		info.isValid = true;

		// set all validity bools according to the flags returned by our VstTimeInfo request
		info.tempoIsValid = (context->state & ProcessContext::kTempoValid) != 0;
		info.ppqPosIsValid = (context->state & ProcessContext::kProjectTimeMusicValid) != 0;
		info.barsIsValid = (context->state & ProcessContext::kBarPositionValid) != 0;
		info.timeSigIsValid = (context->state & ProcessContext::kTimeSigValid) != 0;
		info.samplesToNextBarIsValid =
		    (info.tempoIsValid && info.ppqPosIsValid) && (info.barsIsValid && info.timeSigIsValid);
		info.cyclePosIsValid = (context->state & ProcessContext::kCycleValid) != 0;
#if 0 // TODO: Not in ProcessContext directly
		info.playbackChanged = (context->state & kVstTransportChanged) != 0;
#endif
		info.playbackIsOccuring = (context->state & ProcessContext::kPlaying) != 0;
		info.cycleIsActive = (context->state & ProcessContext::kCycleActive) != 0;

		// these can always be counted on, unless the VstTimeInfo pointer was null
		info.samplePos = context->projectTimeSamples;
		info.sampleRate = context->sampleRate;

		if (info.tempoIsValid)
		{
			info.tempo = context->tempo;
			info.tempoBPS = context->tempo / 60.0;
			info.numSamplesInBeat = context->sampleRate / info.tempoBPS;
		}

		// get the song beat position of our precise current location
		if (info.ppqPosIsValid)
			info.ppqPos = context->projectTimeMusic;

		// get the song beat position of the beginning of the previous measure
		if (info.barsIsValid)
		{
			info.barStartPos = context->barPositionMusic;
		}
		else
		{
			info.barStartPos = context->projectTimeMusic; //????????????
		}

		// get the numerator of the time signature - this is the number of beats per measure
		if (info.timeSigIsValid)
		{
			info.timeSigNumerator = context->timeSigNumerator;
			info.timeSigDenominator = context->timeSigDenominator;
			// it will screw up the while loop below bigtime if timeSigNumerator isn't a positive
			// number
			if (info.timeSigNumerator <= 0)
				info.timeSigNumerator = 4;
		}

		// do some calculations for this one
		if (info.samplesToNextBarIsValid)
		{
			double distanceToNextBarPPQ;
			// calculate the distance in beats to the upcoming measure beginning point
			if (info.barStartPos == info.ppqPos)
				distanceToNextBarPPQ = 0.0;
			else
				distanceToNextBarPPQ =
				    info.barStartPos + (double)(info.timeSigNumerator) - info.ppqPos;

			// do this stuff because some hosts (Cubase) give kind of wacky barStartPos sometimes
			while (distanceToNextBarPPQ < 0.0)
				distanceToNextBarPPQ += (double)(info.timeSigNumerator);
			while (distanceToNextBarPPQ >= (double)(info.timeSigNumerator)) // THIS WAS > and now >=
				distanceToNextBarPPQ -= (double)(info.timeSigNumerator);

			// convert the value for the distance to the next measure from beats to samples
			// info.numSamplesToNextBar = (long) (distanceToNextBarPPQ *
			// info.numSamplesInBeat);

			info.numSamplesToNextBar =
			    (distanceToNextBarPPQ * context->sampleRate * 60.0) / context->tempo;

			if (info.numSamplesToNextBar < 0) // just protecting again against wacky values
				info.numSamplesToNextBar = 0;
		}

		if (info.cyclePosIsValid)
		{
			info.cycleStartPos = context->cycleStartMusic;
			info.cycleEndPos = context->cycleEndMusic;
		}
	}

	std::unique_ptr<SupaTriggerAlgoFloat> floatAlgo;
	std::unique_ptr<SupaTriggerAlgoDouble> doubleAlgo;

	SupaTriggerParameters parameter;
};

//------------------------------------------------------------------------
FUnknown* createSupaTriggerProcessor (void*)
{
	auto instance = new SupaTriggerProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
