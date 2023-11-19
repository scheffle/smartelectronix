#include "SmexoscopeCommon.h"

#include "public.sdk/source/vst/utility/audiobuffers.h"
#include "public.sdk/source/vst/utility/processdataslicer.h"
#include "public.sdk/source/vst/utility/sampleaccurate.h"
#include "public.sdk/source/vst/utility/dataexchange.h"
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <variant>

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
static constexpr DataExchangeBlock InvalidDataExchangeBlock = {nullptr, 0,
															   InvalidDataExchangeBlockID};

//------------------------------------------------------------------------
struct SmexoscopeProcessor final : AudioEffect
{
	SmexoscopeProcessor ()
	{
		setControllerClass (SmexoscopeControllerUID);
		for (auto index = 0u; index < parameter.size (); ++index)
			parameter[index] = smexoscopeParameterDescriptions[index].default_normalized;
		processContextRequirements.wantsSystemTime ();
	}

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		tresult result = AudioEffect::initialize (context);
		if (result != kResultOk)
			return result;
		addAudioInput (u"Stereo In", Vst::SpeakerArr::kStereo);
		addAudioOutput (u"Stereo Out", Vst::SpeakerArr::kStereo);
		dataExchange = std::make_unique<DataExchangeHandler> (
			this, [this] (auto& config, const auto& processSetup) {
				constexpr auto milliseconds = 5.;
				auto numSamples = processSetup.sampleRate * milliseconds / 1000.;
				if (numSamples < processSetup.maxSamplesPerBlock)
					numSamples = processSetup.maxSamplesPerBlock;
				config.blockSize = calculateSmexoscopeExchangeDataSize (numSamples);
				config.numBlocks = 5;
				maxSamplesInDataExchange = numSamples;
				return true;
			});
		return kResultOk;
	}
	tresult PLUGIN_API terminate () override
	{
		dataExchange.reset ();
		return AudioEffect::terminate ();
	}
	tresult PLUGIN_API connect (IConnectionPoint* other) override
	{
		auto res = AudioEffect::connect (other);
		dataExchange->onConnect (other, getHostContext ());
		return res;
	}
	tresult PLUGIN_API disconnect (IConnectionPoint* other) override
	{
		dataExchange->onDisconnect (other);
		return AudioEffect::disconnect (other);
	}
	tresult PLUGIN_API setActive (TBool state) override
	{
		if (state)
			dataExchange->onActivate (processSetup);
		else
		{
			dataExchange->onDeactivate ();
			exchangeBlock = InvalidDataExchangeBlock;
		}
		return AudioEffect::setActive (state);
	}
	tresult PLUGIN_API setupProcessing (ProcessSetup& newSetup) override
	{
		AudioEffect::setupProcessing (newSetup);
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
		return symbolicSampleSize == kSample32 ? kResultTrue : kResultFalse;
	}

	tresult PLUGIN_API setState (Steinberg::IBStream* state) override
	{
		if (auto params = loadSmexoscopeState (state))
		{
			parameter = *params;
			return kResultTrue;
		}
		return kInternalError;
	}
	tresult PLUGIN_API getState (Steinberg::IBStream* state) override
	{
		if (saveSmexoscopeState (parameter, state))
			return kResultTrue;
		return kInternalError;
	}

	void setParameter (ParamID param, ParamValue value) { parameter[param] = value; }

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

	SmexoscopeExchangeData* getExchangeBlock (const ProcessContext* processContext)
	{
		if (exchangeBlock == InvalidDataExchangeBlock)
		{
			exchangeBlock = dataExchange->getCurrentOrNewBlock ();
			if (exchangeBlock == InvalidDataExchangeBlock)
				return nullptr;
			auto data = getExchangeBlock (processContext);
			data->sampleRate = static_cast<int32_t> (processContext->sampleRate);
			data->systemTime = processContext->systemTime;
			data->numSamples = 0u;
		}
		return reinterpret_cast<SmexoscopeExchangeData*> (exchangeBlock.data);
	}

	tresult PLUGIN_API process (ProcessData& data) override
	{
		if (data.inputParameterChanges)
			handleParameterChanges (data.inputParameterChanges);

		if (data.numSamples <= 0)
			return kResultTrue;

		using Buffer = std::array<float*, 2>;
		Buffer inputs;
		Buffer outputs;
		auto& ins = data.inputs[0];
		inputs[0] = getChannelBuffers<kSample32> (ins)[0];
		inputs[1] = getChannelBuffers<kSample32> (ins)[1];
		auto& outs = data.outputs[0];
		outputs[0] = getChannelBuffers<kSample32> (outs)[0];
		outputs[1] = getChannelBuffers<kSample32> (outs)[1];

		auto smexData = (parameter[SmexoscopeParam::Freeze] < 0.5)
							? getExchangeBlock (data.processContext)
							: nullptr;
		if (smexData)
		{
			auto channelIndex = parameter[SmexoscopeParam::Channel] < 0.5 ? 0 : 1;
			for (int32_t sampleIndex = 0; sampleIndex < data.numSamples; ++sampleIndex)
			{
				smexData->samples[smexData->numSamples] = inputs[channelIndex][sampleIndex];
				if ((++smexData->numSamples) >= maxSamplesInDataExchange)
				{
					exchangeBlock = InvalidDataExchangeBlock;
					if (!dataExchange->sendCurrentBlock ())
						break;
					smexData = getExchangeBlock (data.processContext);
					if (smexData == nullptr)
						break;
					smexData->systemTime +=
						(static_cast<int64> (sampleIndex) * 1000000) / smexData->sampleRate;
				}
			}
		}

		for (auto index = 0; index < 2; ++index)
		{
			if (inputs[index] != outputs[index])
				memcpy (outputs[index], inputs[index], data.numSamples * sizeof (Sample32));
		}
		outs.silenceFlags = ins.silenceFlags;

		return kResultTrue;
	}

	SmexoscopeParameters parameter {{}};
	std::unique_ptr<DataExchangeHandler> dataExchange;
	uint32_t maxSamplesInDataExchange {};
	DataExchangeBlock exchangeBlock {InvalidDataExchangeBlock};
};

//------------------------------------------------------------------------
FUnknown* createSmexoscopeProcessor (void*)
{
	auto instance = new SmexoscopeProcessor ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
} // SmartElectronix
