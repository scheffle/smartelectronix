#include "CyanideAlgo.h"
#include "ShaperView.h"
#include "vstgui/vstgui.h"

//------------------------------------------------------------------------
namespace SmartElectronix {

using namespace VSTGUI;

//------------------------------------------------------------------------
ShaperView::ShaperView (SplinePointDataSet& dataSet, const DataSetChangedCallback& changeCallback)
: CView ({0, 0, 10, 10}), dataSet (dataSet), changedCallback (changeCallback)
{
	hHandle = makeOwned<CBitmap> (CPoint (10, 10));
	onSizeChange ();
}

//------------------------------------------------------------------------
void ShaperView::setHandle (VSTGUI::CBitmap* handle)
{
	hHandle = handle;
	onSizeChange ();
}

//------------------------------------------------------------------------
bool ShaperView::removed (CView* parent)
{
	++futureToken; // cancel pending calculations
	if (timer)
	{
		timer->stop ();
		timer = nullptr;
	}
	return CView::removed (parent);
}

//------------------------------------------------------------------------
void ShaperView::onSizeChange ()
{
	constexpr CCoord border = 2.;
	CPoint handleSize = hHandle ? hHandle->getSize () : CPoint {0., 0.};

	minx = (static_cast<int32_t> (handleSize.x) >> 1) + 1;
	miny = (static_cast<int32_t> (handleSize.y) >> 1) + 1;
	maxx = (getWidth () - border) - minx - 1;
	maxy = (getHeight () - border) - miny - 1;
	minx += border;
	miny += border;
	changed (false);
}

//------------------------------------------------------------------------
void ShaperView::setViewSize (const CRect& rect, bool invalid)
{
	CView::setViewSize (rect, invalid);
	onSizeChange ();
}

//------------------------------------------------------------------------
void ShaperView::onMouseDownEvent (VSTGUI::MouseDownEvent& event)
{
	if (event.buttonState.isLeft () == false)
		return;
	SplinePoint mousePoint;
	ConvertFromScreen (event.mousePosition, mousePoint);
	if (event.modifiers.is (ModifierKey::Alt) || event.clickCount > 1)
	{
		if (onRButtonDown (mousePoint))
		{
			event.ignoreFollowUpMoveAndUpEvents (true);
			return;
		}
	}
	else if (onLButtonDown (mousePoint))
	{
		if (selectedIndex == -1)
		{
			event.ignoreFollowUpMoveAndUpEvents (true);
			return;
		}
		onMouseMove (mousePoint);
	}
	event.consumed = true;
}

//------------------------------------------------------------------------
void ShaperView::onMouseMoveEvent (VSTGUI::MouseMoveEvent& event)
{
	if (event.buttonState.isLeft ())
	{
		SplinePoint mousePoint;
		ConvertFromScreen (event.mousePosition, mousePoint);
		onMouseMove (mousePoint);
		event.consumed = true;
	}
}

//------------------------------------------------------------------------
void ShaperView::onMouseUpEvent (VSTGUI::MouseUpEvent& event)
{
	if (event.buttonState.isLeft ())
	{
		SplinePoint mousePoint;
		ConvertFromScreen (event.mousePosition, mousePoint);
		OnLButtonUp (mousePoint);
		event.consumed = true;
	}
}

//------------------------------------------------------------------------
void ShaperView::onMouseCancelEvent (VSTGUI::MouseCancelEvent& event)
{
	selectedIndex = -1; // no point selected
}

//------------------------------------------------------------------------
bool ShaperView::onLButtonDown (SplinePoint point)
{
	/*if(point.x < 0 || point.x > 1 || point.y < 0 || point.y > 1)
		return false;*/

	double x = point.x;
	double y = point.y;

	selectedIndex = -1; // no point selected

	double dist;

	for (int32_t i = 0; i < dataSet.numPoints; i++)
	{
		dist = (x - dataSet.points[i].x) * (x - dataSet.points[i].x) +
			   (y - dataSet.points[i].y) * (y - dataSet.points[i].y);
		if (dist < DISTANCE)
		{
			selectedIndex = i;

			return true;
		}
	}

	if (point.x < 0 || point.x > 1 || point.y < 0 || point.y > 1)
		return false;

	// we've got a new point at (x,y)!
	if ((selectedIndex == -1) && (dataSet.numPoints < SplinePointDataSet::MaxPoints))
	{
		InsertPoint (x, y);
		invalid ();

		return true;
	}

	return false;
}

//------------------------------------------------------------------------
bool ShaperView::OnLButtonUp (SplinePoint point)
{
	selectedIndex = -1; // no point selected
	return false;
}

//------------------------------------------------------------------------
bool ShaperView::onRButtonDown (SplinePoint point)
{
	double x = point.x;
	double y = point.y;

	selectedIndex = -1; // no point selected

	double dist;

	for (int32_t i = 1; i < dataSet.numPoints - 1;
		 i++) // we don't want to remove the endpoints, now do we?
	{
		dist = (x - dataSet.points[i].x) * (x - dataSet.points[i].x) +
			   (y - dataSet.points[i].y) * (y - dataSet.points[i].y);
		if (dist < DISTANCE)
		{
			selectedIndex = i;
			break;
		}
	}

	if ((selectedIndex != -1) && (dataSet.numPoints > 2))
	{
		// we've hit a point, remove it
		for (long i = selectedIndex; i < dataSet.numPoints; i++)
			dataSet.points[i] = dataSet.points[i + 1];

		selectedIndex = -1;

		dataSet.numPoints--;
		changed ();

		invalid ();
		return true;
	}

	return false;
}

//------------------------------------------------------------------------
bool ShaperView::onMouseMove (SplinePoint point)
{
	double x = (double)point.x;
	double y = (double)point.y;

	if (selectedIndex != -1)
	{
		if (selectedIndex == 0 || selectedIndex == dataSet.numPoints - 1)
		{
			if ((y > 0) && (y < 1))
			{
				if (dataSet.points[selectedIndex].y != y)
				{
					dataSet.points[selectedIndex].y = y;
					changed ();
					invalid ();
				}
				return true;
			}
			else
			{
				if (y < 1) // we're under miny for sure
				{
					if (dataSet.points[selectedIndex].y != 0)
					{
						dataSet.points[selectedIndex].y = 0;
						changed ();
						invalid ();
					}
					return true;
				}
				else
				{
					if (dataSet.points[selectedIndex].y != 1)
					{
						dataSet.points[selectedIndex].y = 1;
						changed ();
						invalid ();
					}
					return true;
				}
			}
		}
		else
		{
			if ((x > dataSet.points[selectedIndex - 1].x) &&
				(x < dataSet.points[selectedIndex + 1].x))
			{
				dataSet.points[selectedIndex].x = x;
				if ((y > 0) && (y < 1))
					dataSet.points[selectedIndex].y = y;
				else
				{
					if (y < 0)
						dataSet.points[selectedIndex].y = 0;
					else if (y > 1)
						dataSet.points[selectedIndex].y = 1;
				}

				changed ();
				invalid ();
				return true;
			}
			else
			{
				// the user will NEVER notice the small increments
				// unless he's willing to add 10000 points :)
				// and it saves us a LOT of headaches!!!
				if (x >= dataSet.points[selectedIndex + 1].x)
					dataSet.points[selectedIndex].x =
						dataSet.points[selectedIndex + 1].x - 0.00001f;
				else
					dataSet.points[selectedIndex].x =
						dataSet.points[selectedIndex - 1].x + 0.00001f;

				if ((y > 0) && (y < 1))
					dataSet.points[selectedIndex].y = point.y;
				else
				{
					if (y < 0)
						dataSet.points[selectedIndex].y = 0;
					else if (y > 1)
						dataSet.points[selectedIndex].y = 1;
				}

				changed ();
				invalid ();
				return true;
			}
		}
	}
	return false;
}

//------------------------------------------------------------------------
void ShaperView::draw (CDrawContext* OSDC)
{
	auto size = getViewSize ();
	CGraphicsTransform tm;
	tm.translate (size.getTopLeft ());
	CDrawContext::Transform ctm (*OSDC, tm);

	// draw background
	CRect R (0, 0, size.getWidth (), size.getHeight ());
	CPoint offset (size.left, size.top);

	// the spline
	if (dataSet.numPoints >= SplinePointDataSet::degree)
	{
		OSDC->setFrameColor (MakeCColor (0, 0, 0, 200));
		OSDC->setLineWidth (OSDC->getHairlineSize ());
		DrawBSpline (OSDC);
	}
	else
	{
		OSDC->setFrameColor (kBlackCColor);
		OSDC->setLineWidth (1.5);
		DrawSpline (OSDC);
	}

	// handles & guides...
	CCoord x, y;

	CCoord dx = (CCoord)(hHandle->getWidth () * 0.5);
	CCoord dy = (CCoord)(hHandle->getHeight () * 0.5);

	OSDC->setLineStyle (kLineSolid);
	OSDC->setLineWidth (1.);

	CPoint P1, P2;
	if (guides)
	{
		OSDC->setFrameColor (MakeCColor (255, 255, 255, 120));
		ConvertToScreen (dataSet.points[0], P1);
		for (int32_t i = 0; i < dataSet.numPoints; i++)
		{
			this->ConvertToScreen (dataSet.points[i], P2);
			OSDC->drawLine (P1, P2);
			x = (P2.x - dx);
			y = (P2.y - dy);

			R (x, y, x + hHandle->getWidth (), y + hHandle->getHeight ());

			hHandle->draw (OSDC, R);
			P1 = P2;
		}
	}
	else
	{
		for (int32_t i = 0; i < dataSet.numPoints; i++)
		{
			this->ConvertToScreen (dataSet.points[i], P2);

			x = (P2.x - dx);
			y = (P2.y - dy);

			R (x, y, x + hHandle->getWidth (), y + hHandle->getHeight ());

			hHandle->draw (OSDC, R);
		}
	}
	setDirty (false);
}

//------------------------------------------------------------------------
VSTGUI::LineList ShaperView::createSplinePoints (uint64_t token) const
{
	VSTGUI::LineList list;
	list.reserve (200);
	double dt = 1 / ((double)N_LINES);
	SplinePoint p1, p2;
	CPoint P1, P2;

	auto canceled = [&] () {
		return token != futureToken.load ();
	};

	p1 = RecursiveSpline (dataSet.points.data (), 0, dataSet.numPoints - 1, 0., canceled);
	if (canceled ())
		return {};
	ConvertToScreen (p1, P1);
	for (double t = dt; t <= 1 && !canceled (); t += dt)
	{
		p2 = RecursiveSpline (dataSet.points.data (), 0, dataSet.numPoints - 1, t, canceled);
		ConvertToScreen (p2, P2);
		list.emplace_back (P1, P2);
		P1 = P2;
	}

	p2 = RecursiveSpline (dataSet.points.data (), 0, dataSet.numPoints - 1, 1., canceled);
	ConvertToScreen (p2, P2);
	list.emplace_back (P1, P2);
	return list;
}

//------------------------------------------------------------------------
void ShaperView::changed (bool callChangeCallback)
{
	auto token = ++futureToken;
	if (dataSet.numPoints >= SplinePointDataSet::degree)
	{
		futureBSplinePoints = std::async (std::launch::async, [this, token] () {
			auto canceled = [&] () {
				return token != futureToken.load ();
			};
			return bspline<N_LINES> (dataSet.numPoints - 1, SplinePointDataSet::degree,
									 dataSet.points.data (), canceled);
		});
	}
	else
	{
		futureSplinePoints = std::async (std::launch::async,
										 [this, token] () { return createSplinePoints (token); });
	}

	if (callChangeCallback)
		changedCallback ();
	if (!timer)
	{
		timer = makeOwned<CVSTGUITimer> (
			[this] (auto) {
				using namespace std::chrono_literals;
				if (dataSet.numPoints >= SplinePointDataSet::degree)
				{
					if (futureBSplinePoints.valid () &&
						futureBSplinePoints.wait_for (1ns) == std::future_status::ready)
					{
						bsplinePoints = std::move (futureBSplinePoints.get ());
						invalid ();
						timer->stop ();
						timer = nullptr;
					}
				}
				else if (futureSplinePoints.valid () &&
						 futureSplinePoints.wait_for (1ns) == std::future_status::ready)
				{
					splinePoints = std::move (futureSplinePoints.get ());
					invalid ();
					timer->stop ();
					timer = nullptr;
				}
			},
			16);
	}
}

//------------------------------------------------------------------------
void ShaperView::DrawSpline (CDrawContext* OSDC) const
{
	if (!splinePoints.empty ())
		OSDC->drawLines (splinePoints);
}

//------------------------------------------------------------------------
void ShaperView::DrawBSpline (CDrawContext* OSDC) const
{
	if (bsplinePoints.empty ())
		return;

	CPoint P1, P2;

	ConvertToScreen (bsplinePoints[0], P1);
	for (auto i = 1u; i < bsplinePoints.size (); ++i)
	{
		ConvertToScreen (bsplinePoints[i], P2);
		OSDC->drawLine (P1, P2);
		P2 = P1;
	}
}

//------------------------------------------------------------------------
void ShaperView::InsertPoint (double x, double y)
{
	int32_t i;
	for (i = 1; i < dataSet.numPoints; i++)
		if (x < dataSet.points[i].x)
			break;

	for (int32_t j = dataSet.numPoints; j > i; j--)
		dataSet.points[j] = dataSet.points[j - 1];

	dataSet.points[i].x = x;
	dataSet.points[i].y = y;

	selectedIndex = i;

	dataSet.numPoints++;
	changed ();
}

//------------------------------------------------------------------------
void ShaperView::ConvertToScreen (SplinePoint p, CPoint& P) const
{
	P.x = (p.x * (maxx - minx) + minx);
	P.y = (p.y * (maxy - miny) + miny);
}

//------------------------------------------------------------------------
void ShaperView::ConvertFromScreen (CPoint P, SplinePoint& p) const
{
	p.x = (P.x - minx - getViewSize ().left) / (maxx - minx);
	p.y = (P.y - miny - getViewSize ().top) / (maxy - miny);
}

//------------------------------------------------------------------------
void ShaperView::setGuides (bool g)
{
	if (guides != g)
	{
		guides = g;
		invalid ();
	}
}

//------------------------------------------------------------------------
void ShaperView::reset ()
{
	dataSet.reset ();
	changed (false);
	invalid ();
}

//------------------------------------------------------------------------
bool ShaperView::getSelectedXY (float& x, float& y) const
{
	if (selectedIndex >= 0 && selectedIndex < dataSet.numPoints)
	{
		x = dataSet.points[selectedIndex].x;
		y = 1.f - dataSet.points[selectedIndex].y;
		return true;
	}
	else
	{
		return false;
	}
}

//------------------------------------------------------------------------
} // SmartElectronix
