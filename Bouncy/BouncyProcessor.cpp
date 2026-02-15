#include "BouncyAlgo.h"

#include "public.sdk/source/vst/utility/audiobuffers.h"
#include "public.sdk/source/vst/utility/processdataslicer.h"
#include "public.sdk/source/vst/utility/sampleaccurate.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstevents.h"
#include <memory>

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
struct BouncyProcessor final : AudioEffect
{
	BouncyProcessor ()
	{
		setControllerClass (BouncyControllerUID);
		for (auto index = 0u; index < parameter.size (); ++index)
			parameter[index] = (bouncyParameterDescriptions[index].default_normalized);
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
				floatAlgo = std::make_unique<BouncyAlgoFloat> ();
			floatAlgo->setSampleRate (newSetup.sampleRate);
		}
		else
		{
			floatAlgo.reset ();
			if (!doubleAlgo)
				doubleAlgo = std::make_unique<BouncyAlgoDouble> ();
			doubleAlgo->setSampleRate (newSetup.sampleRate);
		}
		needBouncyDelayUpdate = true;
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
		if (auto params = loadBouncyState (state))
		{
			parameter = *params;
			return kResultTrue;
		}
		return kInternalError;
	}
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override
	{
		if (saveBouncyState (parameter, state))
			return kResultTrue;
		return kInternalError;
	}

	void setParameter (ParamID param, ParamValue value)
	{
		if (param == asIndex (BouncyParam::MaxDelay))
		{
			double beatzf = value * NUM_BEATS * 8;
			uint32_t beatzi = (uint32_t)beatzf;
			value = (beatzi / NUM_BEATS) / 8.;
		}
		parameter[param] = value;
		needBouncyDelayUpdate = true;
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
		if (data.processContext && data.processContext->state & ProcessContext::kTempoValid)
		{
			auto newBpm = data.processContext->tempo;
			if (newBpm < 10)
				newBpm = 180.;
			if (newBpm != bpm)
			{
				bpm = newBpm;
				needBouncyDelayUpdate = true;
			}
		}

		if (data.inputParameterChanges)
			handleParameterChanges (data.inputParameterChanges);

		if (data.numSamples <= 0)
			return kResultTrue;

		if (needBouncyDelayUpdate)
			updateBouncyDelay ();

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

	void updateBouncyDelay ()
	{
		auto x = (parameter[asIndex (BouncyParam::MaxDelay)] * 60.f * NUM_BEATS) /
				 (bpm * BouncyAlgoFloat::MAX_DELAY);
		x = std::clamp (x, 0., 1.);
		if (floatAlgo)
		{
			floatAlgo->setParameters (x, parameter[asIndex (BouncyParam::DelayShape)],
									  parameter[asIndex (BouncyParam::AmpShape)],
									  parameter[asIndex (BouncyParam::RandAmp)]);
		}
		else if (doubleAlgo)
		{
			doubleAlgo->setParameters (x, parameter[asIndex (BouncyParam::DelayShape)],
									   parameter[asIndex (BouncyParam::AmpShape)],
									   parameter[asIndex (BouncyParam::RandAmp)]);
		}
		needBouncyDelayUpdate = false;
	}

	template<SymbolicSampleSizes SampleSize, typename Algo>
	void process (Algo* algo, Steinberg::Vst::ProcessData& data)
	{
		using SampleType =
			std::conditional_t<SampleSize == SymbolicSampleSizes::kSample32, float, double>;
		typename Algo::Buffer inputs;
		typename Algo::Buffer outputs;

		if (parameter[BouncyParam::Bypass] > 0.5)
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
			auto& ins = data.inputs[0];
			inputs[0] = getChannelBuffers<SampleSize> (ins)[0];
			inputs[1] = getChannelBuffers<SampleSize> (ins)[1];
			auto& outs = data.outputs[0];
			outputs[0] = getChannelBuffers<SampleSize> (outs)[0];
			outputs[1] = getChannelBuffers<SampleSize> (outs)[1];
			algo->process (inputs, outputs, data.numSamples);
		}
	}

	std::unique_ptr<BouncyAlgoFloat> floatAlgo;
	std::unique_ptr<BouncyAlgoDouble> doubleAlgo;
	BouncyParameters parameter {{}};
	double bpm {120.};
	bool needBouncyDelayUpdate {true};
};

//------------------------------------------------------------------------
FUnknown* createBouncyProcessor (void*)
{
	auto instance = new BouncyProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
