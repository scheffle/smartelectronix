#pragma once

#include "CyanideCommon.h"
#include "vstgui/lib/cview.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

//------------------------------------------------------------------------
class ShaperView : public VSTGUI::CView
{
public:
	using SplinePoint = SplinePoint<double>;
	using DataSetChangedCallback = std::function<void ()>;

	ShaperView (SplinePointDataSet& dataSet, const DataSetChangedCallback& changeCallback);

	void setHandle (VSTGUI::CBitmap* handle);
	void setViewSize (const VSTGUI::CRect& rect, bool invalid = true) override;

	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	void onMouseMoveEvent (VSTGUI::MouseMoveEvent& event) override;
	void onMouseUpEvent (VSTGUI::MouseUpEvent& event) override;
	void onMouseCancelEvent (VSTGUI::MouseCancelEvent& event) override;

	void draw (VSTGUI::CDrawContext* OSDC) override;

	bool getSelectedXY (float& x, float& y);
	void reset ();
	void setGuides (bool g);

private:
	static constexpr auto DISTANCE = 0.002;
	static constexpr auto N_LINES = 200;

	void onSizeChange ();

	void DrawSpline (VSTGUI::CDrawContext* OSDC);
	void DrawBSpline (VSTGUI::CDrawContext* OSDC);

	bool onMouseMove (SplinePoint point);
	bool OnLButtonUp (SplinePoint point);
	bool onLButtonDown (SplinePoint point);
	bool onRButtonDown (SplinePoint point);
	void ConvertToScreen (SplinePoint p, VSTGUI::CPoint& P);
	void ConvertFromScreen (VSTGUI::CPoint P, SplinePoint& p);
	void InsertPoint (double x, double y);

	VSTGUI::SharedPointer<VSTGUI::CBitmap> hHandle;

	SplinePoint lines[N_LINES];

	float minx {}, miny {}, maxx {}, maxy {};

	int32_t selectedIndex {-1};

	bool guides {false};

	SplinePointDataSet& dataSet;
	DataSetChangedCallback changed;
};

//------------------------------------------------------------------------
} // SmartElectronix
