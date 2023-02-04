// MultiStateButton.cpp: implementation of the CMultiStateButton class.
//
//////////////////////////////////////////////////////////////////////

#include "MultiStateButton.h"
#include "vstgui/lib/cbitmap.h"
#include "vstgui/lib/events.h"
#include "vstgui/uidescription/detail/uiviewcreatorattributes.h"
#include "vstgui/uidescription/iviewcreator.h"
#include "vstgui/uidescription/uiviewfactory.h"

//------------------------------------------------------------------------
namespace VSTGUI {

//------------------------------------------------------------------------
MultiStateButton::MultiStateButton (const CRect& size) : CControl (size, nullptr, -1, nullptr)
{
}

//------------------------------------------------------------------------
MultiStateButton::~MultiStateButton ()
{
}

//------------------------------------------------------------------------
void MultiStateButton::draw (CDrawContext* pContext)
{
	if (auto bitmap = getDrawBackground ())
	{
		if (auto mfb = dynamic_cast<CMultiFrameBitmap*> (bitmap))
		{
			mfb->drawFrame (pContext, mfb->normalizedValueToFrameIndex (getValueNormalized ()),
			                getViewSize ().getTopLeft ());
		}
	}
	setDirty (false);
}

//------------------------------------------------------------------------
void MultiStateButton::onMouseDownEvent (MouseDownEvent& event)
{
	if (!getMouseEnabled ())
		return;
	if (event.buttonState.isLeft () == false)
		return;
	if (auto bitmap = getDrawBackground ())
	{
		if (auto mfb = dynamic_cast<CMultiFrameBitmap*> (bitmap))
		{
			beginEdit ();
			auto frameIndex = mfb->normalizedValueToFrameIndex (getValueNormalized ());
			++frameIndex;
			if (frameIndex >= mfb->getNumFrames ())
				frameIndex = 0;
			auto newValue = mfb->frameIndexToNormalizedValue (frameIndex);
			setValueNormalized (newValue);
			valueChanged ();
			endEdit ();
			invalid ();
		}
	}
	event.consumed = true;
}

//------------------------------------------------------------------------
MultiStateButtonCreator::MultiStateButtonCreator ()
{
	UIViewFactory::registerViewCreator (*this);
}

//------------------------------------------------------------------------
IdStringPtr MultiStateButtonCreator::getViewName () const
{
	return "CMultiStateButton";
}

//------------------------------------------------------------------------
IdStringPtr MultiStateButtonCreator::getBaseViewName () const
{
	return UIViewCreator::kCControl;
}

//------------------------------------------------------------------------
UTF8StringPtr MultiStateButtonCreator::getDisplayName () const
{
	return "Multi State Button";
}

//------------------------------------------------------------------------
CView* MultiStateButtonCreator::create (const UIAttributes& attributes,
                                        const IUIDescription* description) const
{
	return new MultiStateButton ({});
}

//------------------------------------------------------------------------
} // VSTGUI
