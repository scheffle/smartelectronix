#include "H2OAlgo.h"

#include "public.sdk/source/vst/utility/audiobuffers.h"
#include "public.sdk/source/vst/utility/processdataslicer.h"
#include "public.sdk/source/vst/utility/sampleaccurate.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <variant>

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

template <class... Ts>
struct overloaded : Ts...
{
	using Ts::operator ()...;
};
template <class... Ts>
overloaded (Ts...)->overloaded<Ts...>;

//------------------------------------------------------------------------
struct H2OProcessor final : AudioEffect
{
	H2OProcessor ()
	{
		setControllerClass (H2OControllerUID);
		for (auto index = 0u; index < parameter.size (); ++index)
			parameter[index] = h2oParameterDescriptions[index].defaultNormalized;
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
			algo = H2OAlgoFloat ();
		}
		else
		{
			algo = H2OAlgoDouble ();
		}
		for (auto i = 0u; i < static_cast<size_t> (H2OParam::Count); ++i)
			setParameter (i, parameter[i]);
		std::visit (
		    [&] (auto&& a) { a.setupProcess (newSetup.sampleRate, newSetup.maxSamplesPerBlock); },
		    algo);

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
		if (auto params = loadH2OState (state))
		{
			parameter = *params;
			return kResultTrue;
		}
		return kInternalError;
	}
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override
	{
		if (saveH2OState (parameter, state))
			return kResultTrue;
		return kInternalError;
	}

	void setParameter (ParamID param, ParamValue value)
	{
		std::visit (
		    [&] (auto&& a) {
			    switch (static_cast<H2OParam> (param))
			    {
				    case H2OParam::PreAmp:
				    {
					    a.setPreamp (value);
					    break;
				    }
				    case H2OParam::Attack:
				    {
					    a.setAttack (value);
					    break;
				    }
				    case H2OParam::Release:
				    {
					    a.setRelease (value);
					    break;
				    }
				    case H2OParam::Amount:
				    {
					    a.setAmount (value);
					    break;
				    }
				    case H2OParam::PostAmp:
				    {
					    a.setPostamp (value);
					    break;
				    }
				    case H2OParam::Saturate:
				    {
					    a.setSaturate (value);
					    break;
				    }
				    default: break;
			    }
		    },
		    algo);
		parameter[param] = value;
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

		std::visit (
		    overloaded {
		        [&] (auto&& a) {},
		        [&] (H2OAlgoFloat& a) { process<SymbolicSampleSizes::kSample32> (&a, data); },
		        [&] (H2OAlgoDouble& a) { process<SymbolicSampleSizes::kSample64> (&a, data); },
		    },
		    algo);

		return kResultTrue;
	}

	template <SymbolicSampleSizes SampleSize, typename Algo>
	void process (Algo* algo, Steinberg::Vst::ProcessData& data)
	{
		using SampleType =
		    std::conditional_t<SampleSize == SymbolicSampleSizes::kSample32, float, double>;
		typename Algo::StereoBuffer inputs;
		typename Algo::StereoBuffer outputs;

		if (parameter[H2OParam::Bypass] > 0.5)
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
			ProcessDataSlicer slicer (8);
			slicer.process<SampleSize> (data, [&] (ProcessData& data) {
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

	std::variant<H2OAlgoFloat, H2OAlgoDouble> algo;

	H2OParameters parameter {{}};
};

//------------------------------------------------------------------------
FUnknown* createH2OProcessor (void*)
{
	auto instance = new H2OProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
