
#include "CyanideAlgo.h"

#include "public.sdk/source/vst/utility/audiobuffers.h"
#include "public.sdk/source/vst/utility/processdataslicer.h"
#include "public.sdk/source/vst/utility/rttransfer.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
struct CyanideProcessor final : AudioEffect
{
	using TransferDataFloat = RTTransferT<Shaper<float>::DataArray>;
	using TransferDataDouble = RTTransferT<Shaper<double>::DataArray>;

	CyanideProcessor ()
	{
		setControllerClass (CyanideControllerUID);
		for (auto index = 0u; index < parameter.size (); ++index)
			parameter[index].setValue (cyanideParameterDescriptions[index].defaultNormalized);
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
				floatAlgo = std::make_unique<CyanideAlgoFloat> (parameter);
			floatAlgo->setupProcess (newSetup.sampleRate, newSetup.maxSamplesPerBlock);
			floatAlgo->getShaper ().updatedata (dataSet, floatAlgo->getShaper ().getData ());
		}
		else
		{
			floatAlgo.reset ();
			if (!doubleAlgo)
				doubleAlgo = std::make_unique<CyanideAlgoDouble> (parameter);
			doubleAlgo->setupProcess (newSetup.sampleRate, newSetup.maxSamplesPerBlock);
			doubleAlgo->getShaper ().updatedata (dataSet, doubleAlgo->getShaper ().getData ());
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
		if (auto params = loadCyanideState (state))
		{
			parameter = std::move (params->first);
			dataSet = std::move (params->second);
			prepareNewShapeDataArray ();
			return kResultTrue;
		}
		return kInternalError;
	}
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override
	{
		if (saveCyanideState (parameter, dataSet, state))
			return kResultTrue;
		return kInternalError;
	}

	tresult PLUGIN_API notify (IMessage* message) override
	{
		if (!message)
			return kInvalidArgument;
		if (auto data = dataSetFromMessage (*message))
		{
			dataSet = std::move (*data);
			prepareNewShapeDataArray ();
		}
		return kResultTrue;
	}

	void prepareNewShapeDataArray ()
	{
		if (floatAlgo)
		{
			auto dataArray = std::make_unique<Shaper<float>::DataArray> ();
			Shaper<float>::updatedata (dataSet, *dataArray.get ());
			transferDataFloat.transferObject_ui (std::move (dataArray));
		}
		else if (doubleAlgo)
		{
			auto dataArray = std::make_unique<Shaper<double>::DataArray> ();
			Shaper<double>::updatedata (dataSet, *dataArray.get ());
			transferDataDouble.transferObject_ui (std::move (dataArray));
		}
	}

	void setParameter (ParamID param, ParamValue value)
	{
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
			transferDataFloat.accessTransferObject_rt ([&] (auto& data) {
				std::swap (floatAlgo->getShaper ().getData (), data);
			});
			process<SymbolicSampleSizes::kSample32> (floatAlgo.get (), data);
		}
		else if (doubleAlgo)
		{
			transferDataDouble.accessTransferObject_rt ([&] (auto& data) {
				std::swap (doubleAlgo->getShaper ().getData (), data);
			});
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

		if (parameter[CyanideParam::Bypass] > 0.5 || data.inputs[0].silenceFlags & 0x3)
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
			ProcessDataSlicer slicer (32);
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

	std::unique_ptr<CyanideAlgoFloat> floatAlgo;
	std::unique_ptr<CyanideAlgoDouble> doubleAlgo;
	CyanideParameters parameter {{}};
	TransferDataFloat transferDataFloat {};
	TransferDataDouble transferDataDouble {};
	SplinePointDataSet dataSet {};
};

//------------------------------------------------------------------------
FUnknown* createCyanideProcessor (void*)
{
	auto instance = new CyanideProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
