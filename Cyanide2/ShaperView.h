#pragma once

#include "CyanideCommon.h"
#include "vstgui/lib/cview.h"
#include "vstgui/lib/cvstguitimer.h"
#include <future>
#include <array>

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

	bool removed (CView* parent) override;
	void setViewSize (const VSTGUI::CRect& rect, bool invalid = true) override;

	void onMouseDownEvent (VSTGUI::MouseDownEvent& event) override;
	void onMouseMoveEvent (VSTGUI::MouseMoveEvent& event) override;
	void onMouseUpEvent (VSTGUI::MouseUpEvent& event) override;
	void onMouseCancelEvent (VSTGUI::MouseCancelEvent& event) override;

	void draw (VSTGUI::CDrawContext* OSDC) override;

	bool getSelectedXY (float& x, float& y) const;
	void reset ();
	void setGuides (bool g);

private:
	static constexpr auto DISTANCE = 0.002;
	static constexpr auto N_LINES = 200;

	using LineListFuture = std::future<VSTGUI::LineList>;
	using BSplinePoints = std::array<SplinePoint, N_LINES>;
	using BSplineFuture = std::future<BSplinePoints>;

	void onSizeChange ();

	VSTGUI::LineList createSplinePoints (uint64_t token) const;

	void DrawSpline (VSTGUI::CDrawContext* OSDC) const;
	void DrawBSpline (VSTGUI::CDrawContext* OSDC) const;

	bool onMouseMove (SplinePoint point);
	bool OnLButtonUp (SplinePoint point);
	bool onLButtonDown (SplinePoint point);
	bool onRButtonDown (SplinePoint point);
	void ConvertToScreen (SplinePoint p, VSTGUI::CPoint& P) const;
	void ConvertFromScreen (VSTGUI::CPoint P, SplinePoint& p) const;
	void InsertPoint (double x, double y);
	void changed (bool callChangeCallback = true);

	VSTGUI::SharedPointer<VSTGUI::CBitmap> hHandle;

	float minx {}, miny {}, maxx {}, maxy {};

	int32_t selectedIndex {-1};

	bool guides {false};
	bool needSplinePointRecalculation {true};

	SplinePointDataSet& dataSet;
	DataSetChangedCallback changedCallback;
	VSTGUI::LineList splinePoints;
	BSplinePoints bsplinePoints;
	LineListFuture futureSplinePoints;
	BSplineFuture futureBSplinePoints;
	std::atomic<uint64_t> futureToken {};
	VSTGUI::SharedPointer<VSTGUI::CVSTGUITimer> timer;
};

//------------------------------------------------------------------------
} // SmartElectronix
