#include "BouncyCommon.h"
#include "../vst3/loadvst2state.h"
#include "public.sdk/source/vst/utility/stringconvert.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vst3utils/byteorder_stream.h"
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
static constexpr int32 stateID = 'BNCY';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<BouncyParameters> loadBouncyState (Steinberg::IBStream* stream)
{
	if (!stream)
		return {};

	BouncyParameters result;
	if (loadVst2State<BouncyParam, stateID> (*stream, result, asIndex (BouncyParam::Bypass)))
		return {result};

	using namespace vst3utils;
	try
	{
		auto s = make_byte_order_stream<byte_order::little_endian, true> (stream);
		int32 i32;
		s >> i32;
		if (i32 != stateID)
			return {};
		s >> i32;
		if (i32 > stateVersion)
			return {};
		for (auto& p : result)
		{
			double value;
			s >> p;
		}
		return {result};
	}
	catch (const io_error& error)
	{
		return {};
	}
}

//------------------------------------------------------------------------
bool saveBouncyState (const BouncyParameters& parameter, Steinberg::IBStream* stream)
{
	using namespace vst3utils;
	try
	{
		auto s = make_byte_order_stream<byte_order::little_endian, true> (stream);
		s << stateID;
		s << stateVersion;
		for (const auto& p : parameter)
		{
			s << p;
		}
		return true;
	}
	catch (const io_error& error)
	{
		return false;
	}
}

//------------------------------------------------------------------------
} // SmartElectronix
