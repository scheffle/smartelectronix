#include "Preview.h"

#include "vstgui/lib/cdrawcontext.h"

//------------------------------------------------------------------------
namespace SmartElectronix {
using namespace VSTGUI;

//------------------------------------------------------------------------
CPreview::CPreview () : CView ({0, 0, 0, 0}) {}

//------------------------------------------------------------------------
void CPreview::setViewSize (const CRect& rect, bool invalid)
{
	CView::setViewSize (rect, invalid);
	if (sinarray.size () != getViewSize ().getWidth () - X_PAD)
	{
		sinarray.resize (getViewSize ().getWidth () - X_PAD);
		tmparray.resize (getViewSize ().getWidth () - X_PAD);
		fillsine ();
	}
}

//------------------------------------------------------------------------
void CPreview::dataSetChanged (const SplinePointDataSet& dataSet)
{
	shaper.updatedata (dataSet, shaper.getData ());
	invalid ();
}

//------------------------------------------------------------------------
void CPreview::draw (CDrawContext* OSDC)
{
	auto size = getViewSize ();
	CGraphicsTransform tm;
	tm.translate (size.getTopLeft ());
	CDrawContext::Transform ctm (*OSDC, tm);

	auto width = size.getWidth ();
	auto height = size.getHeight ();
	CCoord x = 0.;
	CCoord y = 0.;

	// draw background
	CRect R (0, 0, width, width);

	OSDC->setLineStyle (kLineSolid);
	OSDC->setLineWidth (2.);
	OSDC->setFrameColor (kBlackCColor);

	// line in the middle
	CPoint P1 (X_PAD / 2, height / 2);
	CPoint P2 (width - (X_PAD / 2), height / 2);
	OSDC->drawLine (P1, P2);

	// sinus wave
	P1 (X_PAD / 2, height / 2);
	CCoord i;
	for (i = 0; i < width - X_PAD; i++)
	{
		P2 (X_PAD / 2 + i, ((height / 2) - (float)(height - Y_PAD) * sinarray[i] * 0.5f));
		OSDC->drawLine (P1, P2);
		P1 = P2;
	}
	P2 (width - (X_PAD / 2), height / 2);
	OSDC->drawLine (P1, P2);

	// shaped wave
	OSDC->setLineWidth (1.);
	OSDC->setFrameColor (kWhiteCColor);

	// shape it, baby
	shaper.process (sinarray.data (), tmparray.data (), width - X_PAD);

	P1 (X_PAD / 2, height / 2);

	auto intHeight = static_cast<int32_t> (height);
	for (i = 0; i < width - X_PAD; i++)
	{
		P2 (X_PAD / 2 + i, ((intHeight >> 1) - (float)(height - Y_PAD) * tmparray[i] * 0.5f));
		OSDC->drawLine (P1, P2);
		P1 = P2;
	}

	P2 (width - (X_PAD >> 1), intHeight >> 1);
	OSDC->drawLine (P1, P2);

	setDirty (false);
}

//------------------------------------------------------------------------
void CPreview::fillsine ()
{
	auto width = getWidth ();
	for (long i = 0; i < width - X_PAD; i++)
		sinarray[i] = (float)std::sin ((float)i * 2.0 * 3.1415 / (float)(width - X_PAD));
}

//------------------------------------------------------------------------
} // SmartElectronix
