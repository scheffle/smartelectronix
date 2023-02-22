#include "CrazyIvanAlgo.h"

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
struct CrazyIvanProcessor final : AudioEffect
{
	CrazyIvanProcessor ()
	{
		setControllerClass (CrazyIvanControllerUID);
		randomize (nullptr);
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
				floatAlgo = std::make_unique<CrazyIvanAlgoFloat> (parameter);
			floatAlgo->setupProcess (newSetup.sampleRate, newSetup.maxSamplesPerBlock);
		}
		else
		{
			floatAlgo.reset ();
			if (!doubleAlgo)
				doubleAlgo = std::make_unique<CrazyIvanAlgoDouble> (parameter);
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
		if (auto params = loadCrazyIvanState (state))
		{
			ParamID pid = 0;
			for (auto& p : *params)
			{
				if (pid != asIndex (CrazyIvanParam::Randomize))
					setParameter (pid, p);
				++pid;
			}
			return kResultTrue;
		}
		return kInternalError;
	}
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override
	{
		if (saveCrazyIvanState (parameter, state))
			return kResultTrue;
		return kInternalError;
	}

	void setParameter (ParamID pid, ParamValue value)
	{
		switch (static_cast<CrazyIvanParam> (pid))
		{
			case CrazyIvanParam::Freq1:
			{
				value = sq (value) * 300.;
				break;
			}
			case CrazyIvanParam::Vibfreq:
			case CrazyIvanParam::Dvibfreq:
			{
				value = sq (value) * 10.;
				break;
			}
			case CrazyIvanParam::Feed1:
			case CrazyIvanParam::Feed2:
			{
				value = value * 0.99;
				break;
			}
			case CrazyIvanParam::Mindelay:
			{
				value = value * 10.;
				break;
			}
			case CrazyIvanParam::Maxdelay:
			{
				value = value * 15000.;
				break;
			}
			case CrazyIvanParam::Dist:
			{
				value = value * 30.;
				break;
			}
			case CrazyIvanParam::Bits:
			{
				value = value * 32768. * 0.49;
				break;
			}
			case CrazyIvanParam::Attack:
			case CrazyIvanParam::Release:
			{
				value = value * 200.;
				break;
			}
			case CrazyIvanParam::Amp:
			{
				value = value * 2.;
				break;
			}
			case CrazyIvanParam::Randomize:
			{
				if (value > 0.5)
					doRandomize = true;
				break;
			}
			default: break;
		}
		parameter[pid] = value;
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

	double randbool () const
	{
		if (rand () > (RAND_MAX / 2))
			return 1.f;
		else
			return 0.f;
	}

	double randfloat (double min = 0.f, double max = 1.f) const
	{
		return min + (max - min) * (double)rand () / (double)RAND_MAX;
	}

	void setParameter (CrazyIvanParam param, double value,
	                   IParameterChanges* outputParameterChanges)
	{
		setParameter (asIndex (param), value);
		if (outputParameterChanges)
		{
			int32 index {};
			if (auto queue = outputParameterChanges->addParameterData (asIndex (param), index))
			{
				queue->addPoint (0, value, index);
			}
		}
	}

	void randomize (IParameterChanges* outputParameterChanges)
	{
		setParameter (CrazyIvanParam::Murder, randbool (), outputParameterChanges);
		setParameter (CrazyIvanParam::Bits, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::And, randbool (), outputParameterChanges);
		setParameter (CrazyIvanParam::Xor, randbool (), outputParameterChanges);
		setParameter (CrazyIvanParam::Power, randbool (), outputParameterChanges);
		setParameter (CrazyIvanParam::Freq1, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Dfreq1, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Vibfreq, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Dvibfreq, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Feed1, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Freq2, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Mindelay, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Maxdelay, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Dist, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Feed2, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Damp, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Limiter, 0.3, outputParameterChanges);
		setParameter (CrazyIvanParam::Attack, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Release, randfloat (), outputParameterChanges);
		setParameter (CrazyIvanParam::Amp, 0.5, outputParameterChanges);
		setParameter (CrazyIvanParam::Drywet, 1., outputParameterChanges);
		setParameter (CrazyIvanParam::Randomize, 0., outputParameterChanges);
	}

	tresult PLUGIN_API process (Steinberg::Vst::ProcessData& data) override
	{
		if (data.inputParameterChanges)
			handleParameterChanges (data.inputParameterChanges);

		if (doRandomize)
		{
			randomize (data.outputParameterChanges);
			doRandomize = false;
		}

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

		if (parameter[CrazyIvanParam::Bypass] > 0.5)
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
			algo->setDirty ();
			auto& ins = data.inputs[0];
			inputs[0] = getChannelBuffers<SampleSize> (ins)[0];
			inputs[1] = getChannelBuffers<SampleSize> (ins)[1];
			auto& outs = data.outputs[0];
			outputs[0] = getChannelBuffers<SampleSize> (outs)[0];
			outputs[1] = getChannelBuffers<SampleSize> (outs)[1];
			algo->process (inputs, outputs, data.numSamples);
		}
	}

	std::unique_ptr<CrazyIvanAlgoFloat> floatAlgo;
	std::unique_ptr<CrazyIvanAlgoDouble> doubleAlgo;

	bool doRandomize {false};

	CrazyIvanParameters parameter;
};

//------------------------------------------------------------------------
FUnknown* createCrazyIvanProcessor (void*)
{
	auto instance = new CrazyIvanProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
