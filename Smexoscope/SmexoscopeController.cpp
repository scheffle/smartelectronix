
#include "SmexoscopeCommon.h"
#include "base/source/fstreamer.h"
#include "public.sdk/source/vst/utility/dataexchange.h"
#include "public.sdk/source/vst/utility/systemtime.h"
#include "public.sdk/source/vst/utility/stringconvert.h"
#include "public.sdk/source/vst/vsthelpers.h"
#include "public.sdk/source/main/moduleinit.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "pluginterfaces/base/funknownimpl.h"
#include "vst3utils/parameter.h"
#include "vst3utils/string_conversion.h"
#include "vstgui/lib/controls/ctextlabel.h"
#include "vstgui/lib/iviewlistener.h"
#include "vstgui/plugin-bindings/vst3editor.h"
#include "vstgui/uidescription/uiattributes.h"
#include "vstgui/uidescription/detail/uiviewcreatorattributes.h"

#include <queue>

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace VSTGUI;

static constexpr auto MAX_FLOAT = 150000.f;

static constexpr auto BACK_WIDTH = 825;
static constexpr auto BACK_HEIGHT = 300;

static constexpr auto OSC_WIDTH = 627;
static constexpr auto OSC_HEIGHT = 269;

enum class TriggerType
{
	Free = 0,
	Rising,
	Falling,
	Internal,
};

//------------------------------------------------------------------------
class Description
{
public:
	static UIDescription* get () { return instance ().getAndLoadIfNeeded (); }

	static void onModuleTermination () { instance ().uiDesc = nullptr; }

private:
	static Description& instance ()
	{
		static Description gInstance;
		return gInstance;
	}

	UIDescription* getAndLoadIfNeeded ()
	{
		if (!uiDesc)
			uiDesc = makeOwned<UIDescription> ("Smexoscope.uidesc");
		return uiDesc;
	}

	SharedPointer<UIDescription> uiDesc;
};

//------------------------------------------------------------------------
ModuleTerminator smexoscopeTerminate ([] () { Description::onModuleTermination (); });

//------------------------------------------------------------------------
struct AspectRatioResizableEditor : VST3Editor
{
	using VST3Editor::VST3Editor;

	bool PLUGIN_API open (void* parent, const PlatformType& type) override
	{
		if (VST3Editor::open (parent, type))
		{
			const auto* attr = description->getViewAttributes (viewName.c_str ());
			if (attr)
				attr->getPointAttribute (UIViewCreator::kAttrSize, initialSize);
			calcZoomFactor = zoomFactor;
			return true;
		}
		return false;
	}

	tresult PLUGIN_API onSize (ViewRect* newSize) override
	{
		if (newSize == nullptr)
			return kInvalidArgument;

		if (editingEnabled || initialSize == CPoint {})
			return VST3Editor::onSize (newSize);

		bool firstOpen = false;
		auto factor = calcZoomFactor;
		auto size = calcSize (factor, initialSize);
		if (!firstOpen && size.x != newSize->getWidth () && size.y != newSize->getHeight ())
		{ // this happens on macOS during the animation of zooming the window
			factor = static_cast<double> (newSize->getWidth ()) / initialSize.x;
			factor = std::round (factor * initialSize.x) / initialSize.x;
			size = calcSize (factor, initialSize);
		}
		setZoomFactor (factor);
		return kResultTrue;
	}

	tresult PLUGIN_API checkSizeConstraint (ViewRect* rect) override
	{
		if (rect == nullptr)
			return kInvalidArgument;

		auto f = getFrame ();
		if (editingEnabled || initialSize == CPoint {} || f == nullptr || f->getNbViews () == 0)
			return VST3Editor::checkSizeConstraint (rect);

		const CPoint size (rect->getWidth (), rect->getHeight ());
		auto factor = size.x / initialSize.x;
		if (factor < minZoomFactor)
			factor = minZoomFactor;
		factor = std::round (factor * initialSize.x) / initialSize.x;
		auto newSize = calcSize (factor, initialSize);
		calcZoomFactor = factor;
		if (newSize != size)
		{
			rect->right = rect->left + newSize.x;
			rect->bottom = rect->top + newSize.y;
		}
		return kResultTrue;
	}

	CPoint calcSize (double factor, CPoint size) const
	{
		CPoint res;
		res.x = size.x * factor;
		res.y = size.y * factor;
		return res;
	};

private:
	void setFrameSize (CPoint size, double factor)
	{
		auto autosizingState = frame->getAutosizingEnabled ();
		frame->setAutosizingEnabled (false);
		frame->setTransform (VSTGUI::CGraphicsTransform ().scale (factor, factor));
		frame->setSize (size.x, size.y);
		frame->invalid ();
		frame->setAutosizingEnabled (autosizingState);
	}
	CPoint initialSize {};
	double minZoomFactor {1.};
	double calcZoomFactor {1.};
};

//------------------------------------------------------------------------
struct WaveDisplayView : CView
{
	static constexpr const CPoint mouseOutsidePos = {-1., -1.};

	WaveDisplayView (ParameterContainer& parameters, const PointList& copy, const PointList& peaks,
					 const double& sampleRate, const int32_t& writePos)
	: CView ({})
	, parameters (parameters)
	, copy (copy)
	, peaks (peaks)
	, sampleRate (sampleRate)
	, writePos (writePos)
	{
	}

	ParamValue getParamValue (SmexoscopeParam param)
	{
		if (auto paramObj = parameters.getParameter (asIndex (param)))
		{
			return paramObj->getNormalized ();
		}
		return 0.;
	}

	ParamValue getPlainParamValue (SmexoscopeParam param)
	{
		if (auto paramObj = parameters.getParameter (asIndex (param)))
		{
			return paramObj->toPlain (paramObj->getNormalized ());
		}
		return 0.;
	}

	TriggerType getTriggerType ()
	{
		return static_cast<TriggerType> (getPlainParamValue (SmexoscopeParam::TriggerType));
	}

	void draw (CDrawContext* pContext) override
	{
		CPoint offset (38, 16);
		auto hairlineSize = pContext->getHairlineSize ();
		pContext->setDrawMode (CDrawMode (kAntiAliasing));
		pContext->setLineWidth (hairlineSize);

		// trig-line
		auto triggerType = getTriggerType ();

		if (triggerType == TriggerType::Rising || triggerType == TriggerType::Falling)
		{
			int32_t y = 1 + (int32_t)((1.f - getParamValue (SmexoscopeParam::TriggerLevel)) *
									  (getViewSize ().getHeight () - 2));

			CColor grey (229, 229, 229);
			pContext->setFrameColor (grey);
			pContext->drawLine (CPoint (0, y).offset (offset),
								CPoint (getViewSize ().getWidth () - 1, y).offset (offset));
		}

		// zero-line
		CColor orange (179, 111, 56);
		pContext->setFrameColor (orange);
		pContext->drawLine (
			CPoint (0, getViewSize ().getHeight () * 0.5 - 1).offset (offset),
			CPoint (getViewSize ().getWidth () - 1, getViewSize ().getHeight () * 0.5 - 1)
				.offset (offset));

		// waveform
		const auto& points = (getParamValue (SmexoscopeParam::SyncDraw) > 0.5f) ? copy : peaks;
		double counterSpeedInverse =
			std::pow (10.f, getParamValue (SmexoscopeParam::TimeWindow) * 5.f - 1.5);

		pContext->setLineWidth (1.);
		if (counterSpeedInverse < 1.0) // draw interpolated lines!
		{
			CColor blue (64, 148, 172);
			pContext->setFrameColor (blue);

			double phase = counterSpeedInverse;
			double dphase = counterSpeedInverse;

			double prevxi = points[0].x;
			double prevyi = points[0].y;

			for (int32_t i = 1; i < getViewSize ().getWidth () - 1; i++)
			{
				int32_t index = (int32_t)phase;
				double alpha = phase - (double)index;

				double xi = i;
				double yi = (1.0 - alpha) * points[index * 2].y + alpha * points[(index + 1) * 2].y;

				pContext->drawLine (CPoint (prevxi, prevyi).offset (offset),
									CPoint (xi, yi).offset (offset));
				prevxi = xi;
				prevyi = yi;

				phase += dphase;
			}
		}
		else
		{
			pContext->setFrameColor (MakeCColor (52, 120, 246, 50));
			CPoint p1, p2;
			for (auto i = 0u; i < points.size () - 1; i++)
			{
				p1 = points[i];
				p2 = p1;
				p1.y -= 2.;
				p2.y += 2.;
				pContext->drawLine (p1.offset (offset), p2.offset (offset));
			}

			pContext->setFrameColor (MakeCColor (118, 118, 118));
			for (auto i = 0u; i < points.size () - 1; i++)
			{
				p1 = points[i];
				p2 = points[i + 1];
				pContext->drawLine (p1.offset (offset), p2.offset (offset));
			}
			if (getParamValue (SmexoscopeParam::SyncDraw) < 0.5)
			{
				CColor writePosColor (52, 120, 246, 180);
				pContext->setFillColor (writePosColor);
				CRect r (points[writePos].x, points[writePos].y, points[writePos].x,
						 points[writePos].y);
				r.extend (3., 3.);
				r.offset (offset);
				for (auto i = 0; i < 2; ++i)
				{
					pContext->drawEllipse (r, kDrawFilled);
					r.inset (1., 1.);
				}
			}
		}
		if (currentMousePos == mouseOutsidePos)
			return;

		CPoint whereOffset = currentMousePos;
		whereOffset.offsetInverse (offset);

		pContext->setLineWidth (hairlineSize);
		pContext->drawLine (CPoint (0, whereOffset.y).offset (offset),
							CPoint (getViewSize ().getWidth () - 1, whereOffset.y).offset (offset));
		pContext->drawLine (
			CPoint (whereOffset.x, 0).offset (offset),
			CPoint (whereOffset.x, getViewSize ().getHeight () - 1).offset (offset));

		double gain = std::pow (10., getParamValue (SmexoscopeParam::AmpWindow) * 6. - 3.);
		double y = (-2. * (whereOffset.y + 1.) / (double)OSC_HEIGHT + 1.) / gain;
		double x = whereOffset.x * counterSpeedInverse;
		std::vector<UTF8String> lines;

		char text[256];
		snprintf (text, std::size (text), "y = %.5f", y);
		lines.emplace_back (text);
		snprintf (text, std::size (text), "y = %.5f dB", cf_lin2db (std::abs (y)));
		lines.emplace_back (text);
		snprintf (text, std::size (text), "x = %.2f samples", x);
		lines.emplace_back (text);
		snprintf (text, std::size (text), "x = %.5f seconds", x / sampleRate);
		lines.emplace_back (text);
		snprintf (text, std::size (text), "x = %.5f ms", 1000.f * x / sampleRate);
		lines.emplace_back (text);
		if (x == 0)
			snprintf (text, std::size (text), "x = infinite Hz");
		else
			snprintf (text, std::size (text), "x = %.3f Hz", sampleRate / x);
		lines.emplace_back (text);

		CCoord lineSize = kNormalFontSmaller->getSize ();
		pContext->setFont (kNormalFontSmaller);
		pContext->setFontColor (MakeCColor (0, 0, 0));
		pContext->setFillColor (MakeCColor (0, 0, 0, 180));

		CRect textRect (510, 10, 654, 10 + lineSize);
		textRect.offset (offset);

		for (const auto& str : lines)
		{
			auto width = pContext->getStringWidth (str.getPlatformString ());
			textRect.setWidth (width + 4.);
			pContext->drawRect (textRect, kDrawFilled);
			textRect.offset (0, lineSize);
		}

		textRect = CRect (512, 10, 652, 10 + lineSize);
		textRect.offset (offset);

		pContext->setFontColor (MakeCColor (179, 111, 56));

		for (const auto& str : lines)
		{
			pContext->drawString (str.getPlatformString (), textRect, kLeftText, true);
			textRect.offset (0, lineSize);
		}
	}

	void onMouseMoveEvent (MouseMoveEvent& event) override
	{
		currentMousePos = event.mousePosition;
		if (event.timestamp - mouseMoveEventTimestamp > 16)
		{
			invalid ();
			mouseMoveEventTimestamp = event.timestamp;
		}
	}

	void onMouseEnterEvent (MouseEnterEvent& event) override
	{
		if (auto frame = getFrame ())
		{
#if VSTGUI_NEWER_THAN(4, 13)
			frame->setCursor (CCursorType::kCursorCrosshair);
#else
			frame->setCursor (CCursorType::kCursorIBeam);
#endif
		}
	}

	void onMouseExitEvent (MouseExitEvent& event) override
	{
		if (auto frame = getFrame ())
			frame->setCursor (CCursorType::kCursorDefault);
		currentMousePos = mouseOutsidePos;
		invalid ();
	}

private:
	template<typename T>
	inline T cf_lin2db (T lin)
	{
		if (lin < 9e-51)
			return -1000.; /* prevent invalid operation */
		return 20. * std::log10 (lin);
	}

	ParameterContainer& parameters;
	const PointList& copy;
	const PointList& peaks;
	const double& sampleRate;
	const int32_t& writePos;
	CPoint currentMousePos {mouseOutsidePos};
	uint64_t mouseMoveEventTimestamp {};
};

//------------------------------------------------------------------------
struct SmexoscopeController final
: U::Extends<EditControllerEx1, U::Directly<IDataExchangeReceiver>>,
  VST3EditorDelegate,
  ViewListenerAdapter
{
	static constexpr const auto strThemeDark = "Smexoscope.dark";
	static constexpr const auto strThemeLight = "Smexoscope.light";

	using Parameter = vst3utils::parameter;

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		auto result = Base::initialize (context);
		if (result != kResultTrue)
			return result;

		createParameters ();

		CPoint tmp;
		for (auto j = 0; j < OSC_WIDTH * 2; j += 2)
		{
			tmp.x = j / 2;
			tmp.y = OSC_HEIGHT * 0.5 - 1;
			peaks.push_back (tmp);
			peaks.push_back (tmp);

			tmp.x = j / 2;
			tmp.y = OSC_HEIGHT * 0.5 - 1;
			copy.push_back (tmp);
			copy.push_back (tmp);
		}
		return kResultTrue;
	}
	tresult PLUGIN_API terminate () override
	{
		while (!dataQueue.empty ())
		{
			std::free (dataQueue.front ());
			dataQueue.pop ();
		}

		return Base::terminate ();
	}

	tresult PLUGIN_API setComponentHandler (IComponentHandler* handler) override
	{
		auto res = Base::setComponentHandler (handler);
		if (handler)
			systemTime = SystemTime (handler);
		return res;
	}

	tresult PLUGIN_API setComponentState (IBStream* state) override
	{
		if (auto params = loadSmexoscopeState (state))
		{
			for (auto i = 0; i < SmexoscopeParameters::count (); ++i)
			{
				if (auto param = parameters.getParameter (i))
					param->setNormalized (params->at (i));
			}
			return kResultTrue;
		}
		return kInternalError;
	}

	static constexpr uint32 StateVersion = 0;
	static constexpr uint32 StateIdentifier = 'smed';

	tresult PLUGIN_API setState (IBStream* stream) override
	{
		IBStreamer s (stream, kLittleEndian);
		uint32 v;
		if (!s.readInt32u (v) || v != StateIdentifier)
			return kResultFalse;
		if (!s.readInt32u (v) || v > StateVersion)
			return kResultFalse;
		bool b;
		if (!s.readBool (b))
			return kResultFalse;
		double factor;
		if (!s.readDouble (factor))
			return kResultFalse;
		if (Helpers::isProjectState (stream) == kResultTrue)
		{
			editorName = b ? strThemeDark : strThemeLight;
			editorZoomFactor = factor;
		}
		return kResultTrue;
	}

	tresult PLUGIN_API getState (IBStream* stream) override
	{
		IBStreamer s (stream, kLittleEndian);
		if (!s.writeInt32u (StateIdentifier))
			return kInternalError;
		if (!s.writeInt32u (StateVersion))
			return kInternalError;
		if (!s.writeBool (editorName == strThemeDark ? true : false))
			return kInternalError;
		if (!s.writeDouble (editorZoomFactor))
			return kInternalError;
		return kResultTrue;
	}

	void createParameters ()
	{
		for (auto pid = 0u; pid < SmexoscopeParameters::count (); ++pid)
		{
			auto param = new Parameter (pid, smexoscopeParameterDescriptions[pid]);
			parameters.addParameter (param);
		}
		if (auto param = parameters.getParameter (asIndex (SmexoscopeParam::Bypass)))
			param->getInfo ().flags |= Vst::ParameterInfo::kIsBypass;
		if (auto param = static_cast<Parameter*> (
				parameters.getParameter (asIndex (SmexoscopeParam::TriggerSpeed))))
		{
			param->set_custom_to_plain_func (
				[this] (const auto&, auto norm) { return std::pow (10.0, 2.5 * norm - 5.0) * sampleRate; });
		}
		if (auto param = static_cast<Parameter*> (
				parameters.getParameter (asIndex (SmexoscopeParam::TriggerLimit))))
		{
			param->set_custom_to_plain_func (
				[] (const auto&, auto norm) { return std::round (std::pow (10.f, norm * 4.f)); });
		}
		if (auto param = static_cast<Parameter*> (
				parameters.getParameter (asIndex (SmexoscopeParam::TimeWindow))))
		{
			param->set_custom_to_plain_func (
				[] (const auto&, auto norm) { return std::pow (10., -norm * 5. + 1.5); });
		}
		if (auto param = static_cast<Parameter*> (
				parameters.getParameter (asIndex (SmexoscopeParam::AmpWindow))))
		{
			param->set_custom_to_plain_func (
				[] (const auto&, auto norm) { return std::pow (10., norm * 6. - 3.); });
		}
	}

	tresult PLUGIN_API setParamNormalized (ParamID tag, ParamValue value) override
	{
		triggerRedrawWaveDisplay ();
		return Base::setParamNormalized (tag, value);
	}

	tresult PLUGIN_API notify (IMessage* message) override
	{
		dataExchange.onMessage (message);
		return kResultTrue;
	}

	void PLUGIN_API queueOpened (DataExchangeUserContextID userContextID, uint32 blockSize,
								 TBool& dispatchOnBackgroundThread) override
	{
		dispatchOnBackgroundThread = false;
	}
	void PLUGIN_API queueClosed (DataExchangeUserContextID userContextID) override {}

	void PLUGIN_API onDataExchangeBlocksReceived (DataExchangeUserContextID userContextID,
												  uint32 numBlocks, DataExchangeBlock* blocks,
												  TBool onBackgroundThread) override
	{
		for (auto blockIndex = 0u; blockIndex < numBlocks; ++blockIndex)
		{
			if (auto data = reinterpret_cast<SmexoscopeExchangeData*> (blocks[blockIndex].data))
			{
				auto timeNow = systemTime.get();
				while (!dataQueue.empty ())
				{
					auto d = reinterpret_cast<SmexoscopeExchangeData*> (dataQueue.front ());
					if (d->systemTime > timeNow)
						break;
					dataQueue.pop ();
					processData (*d);
					std::free (d);
				}
				if (data->systemTime <= timeNow)
					processData (*data);
				else
				{
					auto dataSize = calculateSmexoscopeExchangeDataSize (data->numSamples);
					auto d = std::malloc (dataSize);
					memcpy (d, data, dataSize);
					dataQueue.push (d);
				}
			}
		}
	}

	ParamValue getParamValue (SmexoscopeParam param)
	{
		if (auto paramObj = getParameterObject (asIndex (param)))
		{
			return paramObj->getNormalized ();
		}
		return 0.;
	}

	ParamValue getPlainParamValue (SmexoscopeParam param)
	{
		if (auto paramObj = parameters.getParameter (asIndex (param)))
		{
			return paramObj->toPlain (paramObj->getNormalized ());
		}
		return 0.;
	}

	TriggerType getTriggerType ()
	{
		return static_cast<TriggerType> (getPlainParamValue (SmexoscopeParam::TriggerType));
	}

	void processData (SmexoscopeExchangeData& data)
	{
		sampleRate = data.sampleRate;

		float* samples = data.samples;

		// some simple parameter mappings...
		float gain = powf (10.f, getParamValue (SmexoscopeParam::AmpWindow) * 6.f - 3.f);
		float triggerLevel = (getParamValue (SmexoscopeParam::TriggerLevel) * 2.f - 1.f);
		auto triggerType = getTriggerType ();
		int32_t triggerLimit = (int32_t)(pow (10.f, getParamValue (SmexoscopeParam::TriggerLimit) *
														4.f)); // [0=>1 1=>10000
		double triggerSpeed = pow (10.0, 2.5 * getParamValue (SmexoscopeParam::TriggerSpeed) - 5.0);
		double counterSpeed =
			pow (10.f, -getParamValue (SmexoscopeParam::TimeWindow) * 5.f + 1.5); // [0=>10 1=>0.001
		double R = 1.0 - 250.0 / data.sampleRate;
		bool dcOn = getParamValue (SmexoscopeParam::DCKill) > 0.5f;

		for (int32_t i = 0; i < data.numSamples; i++)
		{
			// DC filter...
			intern.dcKill = samples[i] - intern.dcFilterTemp + R * intern.dcKill;

			intern.dcFilterTemp = samples[i];

			if (std::abs (intern.dcKill) < 1e-10)
				intern.dcKill = 0.f;

			// Gain
			float sample = dcOn ? (float)intern.dcKill : samples[i];
			sample = std::clamp (sample * gain, -1.f, 1.f);

			// triggers

			bool trigger = false;

			switch (triggerType)
			{
				case TriggerType::Internal:
				{
					// internal oscillator, nothing fancy
					intern.triggerPhase += triggerSpeed;
					if (intern.triggerPhase >= 1.0)
					{
						intern.triggerPhase -= 1.0;
						trigger = true;
					}
					break;
				}
				case TriggerType::Rising:
				{
					// trigger on a rising edge
					if (sample >= triggerLevel && intern.previousSample < triggerLevel)
						trigger = true;
					break;
				}
				case TriggerType::Falling:
				{
					// trigger on a falling edge
					if (sample <= triggerLevel && intern.previousSample > triggerLevel)
						trigger = true;
					break;
				}
				case TriggerType::Free:
				{
					// trigger when we've run out of the screen area :-)
					if (intern.index >= OSC_WIDTH)
						trigger = true;
					break;
				}
			}

			// if there's a retrigger, but too fast, kill it
			intern.triggerLimitPhase++;
			if (trigger && intern.triggerLimitPhase < triggerLimit &&
				triggerType != TriggerType::Free && triggerType != TriggerType::Internal)
				trigger = false;

			// @ trigger
			if (trigger)
			{
				uint32_t j;

				// zero peaks after the last one
				for (j = intern.index * 2; j < OSC_WIDTH * 2; j += 2)
					peaks[j].y = peaks[j + 1].y = OSC_HEIGHT * 0.5 - 1;

				// copy to a buffer for drawing!
				for (j = 0; j < OSC_WIDTH * 2; j++)
					copy[j].y = peaks[j].y;

				// reset everything
				intern.index = 0;
				intern.counter = 1.0;
				intern.max = -MAX_FLOAT;
				intern.min = MAX_FLOAT;
				intern.triggerLimitPhase = 0;
			}

			// @ sample
			if (sample > intern.max)
			{
				intern.max = sample;
				intern.lastIsMax = true;
			}

			if (sample < intern.min)
			{
				intern.min = sample;
				intern.lastIsMax = false;
			}

			intern.counter += counterSpeed;

			// @ counter
			// the counter keeps track of how many samples/pixel we have
			if (intern.counter >= 1.0)
			{
				if (intern.index < OSC_WIDTH)
				{
					// scale here, better than in the graphics thread :-)
					double max_Y = (OSC_HEIGHT * 0.5 - intern.max * 0.5 * OSC_HEIGHT) - 1.0;
					double min_Y = (OSC_HEIGHT * 0.5 - intern.min * 0.5 * OSC_HEIGHT) - 1.0;

					// thanks to David @ Plogue for this interesting hint!
					peaks[(intern.index << 1)].y = intern.lastIsMax ? min_Y : max_Y;
					peaks[(intern.index << 1) + 1].y = intern.lastIsMax ? max_Y : min_Y;

					intern.index++;
				}

				intern.max = -MAX_FLOAT;
				intern.min = MAX_FLOAT;

				// counter = counter - (int32_t)counter;
				intern.counter -= 1.0;
			}

			// store for edge-triggers !
			intern.previousSample = sample;
		}
		writePos = (intern.index * 2) - 1;
		if (writePos < 0)
			writePos = OSC_WIDTH * 2;
		triggerRedrawWaveDisplay ();
	}

	void triggerRedrawWaveDisplay ()
	{
		std::for_each (waveDisplays.begin (), waveDisplays.end (),
					   [] (auto& display) { display->invalid (); });
	}

	IPlugView* createView (FIDString name) override
	{
		auto view = new AspectRatioResizableEditor (Description::get (), this, editorName.data (),
													"Smexoscope.uidesc");
		view->setZoomFactor (editorZoomFactor);
		return view;
	}

	void onZoomChanged (VST3Editor* editor, double newZoom) override { editorZoomFactor = newZoom; }

	CView* createCustomView (UTF8StringPtr name, const UIAttributes& attributes,
							 const IUIDescription* description, VST3Editor* editor) override
	{
		if (std::string_view (name) == "Wave Display")
		{
			auto display = new WaveDisplayView (parameters, copy, peaks, sampleRate, writePos);
			waveDisplays.emplace_back (display);
			display->registerViewListener (this);
			return display;
		}
		return nullptr;
	}

	COptionMenu* createContextMenu (const CPoint& pos, VST3Editor* editor) override
	{
		auto themeMenu = new COptionMenu ();
		auto item = new CCommandMenuItem (CCommandMenuItem::Desc {"s(M)exoscope light theme"});
		item->setActions ([this, editor] (auto item) {
			editorName = strThemeLight;
			editor->exchangeView (editorName.data ());
		});
		if (editorName == strThemeLight)
			item->setChecked ();
		themeMenu->addEntry (item);
		item = new CCommandMenuItem (CCommandMenuItem::Desc {"s(M)exoscope dark theme"});
		item->setActions ([this, editor] (auto item) {
			editorName = strThemeDark;
			editor->exchangeView (editorName.data ());
		});
		if (editorName == strThemeDark)
			item->setChecked ();
		themeMenu->addEntry (item);
		return themeMenu;
	}

	void viewWillDelete (CView* view) override
	{
		view->unregisterViewListener (this);
		auto it = std::find (waveDisplays.begin (), waveDisplays.end (), view);
		if (it != waveDisplays.end ())
			waveDisplays.erase (it);
	}

	using WaveDisplayList = std::vector<WaveDisplayView*>;

	struct Internal
	{
		bool lastIsMax {};
		int32_t triggerLimitPhase {};
		int32_t index {};
		float max {}, min {}, maxR {}, minR {};
		float previousSample {};
		double triggerPhase {};
		double dcKill {}, dcFilterTemp {};
		double counter {};
	};
	Internal intern;

	PointList copy;
	PointList peaks;
	double sampleRate {44100.};
	int32_t writePos {};

	std::string editorName {strThemeDark};
	double editorZoomFactor {1.};

	WaveDisplayList waveDisplays;

	DataExchangeReceiverHandler dataExchange {this};
	SystemTime systemTime {nullptr};
	std::queue<void*> dataQueue;
};

//------------------------------------------------------------------------
FUnknown* createSmexoscopeController (void*)
{
	auto instance = new SmexoscopeController ();
	return instance->unknownCast ();
}

//------------------------------------------------------------------------
static constexpr int32 stateID = 'h2o ';
static constexpr int32 stateVersion = 1;

//------------------------------------------------------------------------
std::optional<SmexoscopeParameters> loadSmexoscopeState (Steinberg::IBStream* stream)
{
	IBStreamer s (stream, kLittleEndian);
	int32 id;
	if (!s.readInt32 (id) || id != stateID)
		return {};
	int32 version;
	if (!s.readInt32 (version) || version > stateVersion) // future build?
		return {};
	SmexoscopeParameters result;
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
bool saveSmexoscopeState (const SmexoscopeParameters& parameter, Steinberg::IBStream* stream)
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
