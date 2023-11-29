#include "CrazyIvanCommon.h"
#include "../vst3/loadvst2state.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "vst3utils/byteorder_stream.h"
#include "vst3utils/parameter.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;

//------------------------------------------------------------------------
struct CrazyIvanController final : public EditControllerEx1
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
		if (auto params = loadCrazyIvanState (state))
		{
			for (auto i = 0; i < CrazyIvanParameters::count (); ++i)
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
		for (auto pid = 0; pid < CrazyIvanParameters::count (); ++pid)
		{
			auto param = new Parameter (pid, crazyIvanParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		if (auto param = parameters.getParameter (asIndex (CrazyIvanParam::Bypass)))
			param->getInfo ().flags |= Vst::ParameterInfo::kIsBypass;
#if 0
		auto param =
		    static_cast<Parameter*> (parameters.getParameter (asIndex (CrazyIvanParam::Granularity)));
		assert (param);
		param->setCustomToPlainFunc ([&] (const Parameter& param, Vst::ParamValue norm) {
			return (1 << (int32_t) (norm * (7 /*BITSLIDES*/ + 0.5f)));
		});
#endif
	}
};

//------------------------------------------------------------------------
FUnknown* createCrazyIvanController (void*)
{
	auto instance = new CrazyIvanController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'CRZY';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<CrazyIvanParameters> loadCrazyIvanState (Steinberg::IBStream* stream)
{
	if (!stream)
		return {};

	CrazyIvanParameters result;
	if (loadVst2State<CrazyIvanParam, stateID> (*stream, result, asIndex (CrazyIvanParam::Bypass)))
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
	return {result};
}

//------------------------------------------------------------------------
bool saveCrazyIvanState (const CrazyIvanParameters& parameter, Steinberg::IBStream* stream)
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
