#include "BouncyCommon.h"
#include "base/source/fstreamer.h"
#include "public.sdk/source/vst/utility/stringconvert.h"
#include "public.sdk/source/vst/utility/vst2persistence.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vst3utils/parameter.h"
#include "vst3utils/string_conversion.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
struct BouncyController final : EditControllerEx1
{
	using Parameter = vst3utils::parameter;

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		auto result = EditControllerEx1::initialize (context);
		if (result != kResultTrue)
			return result;

		createParameters ();

		return kResultTrue;
	}
	tresult PLUGIN_API terminate () override { return EditControllerEx1::terminate (); }

	tresult PLUGIN_API setComponentState (IBStream* state) override
	{
		if (auto params = loadBouncyState (state))
		{
			for (auto i = 0; i < BouncyParameters::count (); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->at (i));
			}
			return kResultTrue;
		}
		return kInternalError;
	}

	void createParameters ()
	{
		for (auto pid = 0u; pid < BouncyParameters::count (); ++pid)
		{
			auto param = new Parameter (pid, bouncyParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		if (auto param = parameters.getParameter (asIndex (BouncyParam::Bypass)))
			param->getInfo ().flags |= Vst::ParameterInfo::kIsBypass;
	}
};

//------------------------------------------------------------------------
FUnknown* createBouncyController (void*)
{
	auto instance = new BouncyController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'bncy';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
template<typename Proc>
bool revertStreamOnFailure (Steinberg::IBStream& stream, Proc p)
{
	Steinberg::int64 startPos {};
	if (stream.tell (&startPos) != kResultTrue)
		return false;
	if (!p ())
	{
		stream.seek (startPos, Steinberg::IBStream::kIBSeekSet);
		return false;
	}
	return true;
}

//------------------------------------------------------------------------
std::optional<BouncyParameters> loadBouncyState (Steinberg::IBStream* stream)
{
	if (!stream)
		return {};
	BouncyParameters result;
	if (revertStreamOnFailure (*stream, [&] () {
			if (auto vst2State = VST3::tryVst2StateLoad (*stream, {'BNCY'}))
			{
				if (vst2State->programs.empty () ||
					vst2State->programs[vst2State->currentProgram].values.empty ())
					return false; // not compatible
				result[BouncyParam::Bypass] = vst2State->isBypassed ? 1. : 0.;
				uint32_t pId = asIndex (BouncyParam::MaxDelay);
				for (auto& value : vst2State->programs[vst2State->currentProgram].values)
				{
					if (pId >= asIndex (BouncyParam::Bypass))
						return false; // not compatible
					result[pId] = value;
					++pId;
				}
				return true;
			}
			return false;
		}))
	{
		return {result};
	}
	IBStreamer s (stream, kLittleEndian);
	int32 id;
	if (!s.readInt32 (id) || id != stateID)
		return {};
	int32 version;
	if (!s.readInt32 (version) || version > stateVersion) // future build?
		return {};
	for (auto& p : result)
	{
		double value;
		if (!s.readDouble (value))
			return {};
		p = value;
	}
	return {result};
}

//------------------------------------------------------------------------
bool saveBouncyState (const BouncyParameters& parameter, Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	s.writeInt32 (stateID);
	s.writeInt32 (stateVersion);
	for (const auto& p : parameter)
	{
		s.writeDouble (p);
	}
	return true;
}

//------------------------------------------------------------------------
} // SmartElectronix
