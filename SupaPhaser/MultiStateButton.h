// MultiStateButton.h: interface for the CMultiStateButton class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "vstgui/lib/controls/ccontrol.h"
#include "vstgui/uidescription/iviewcreator.h"

namespace VSTGUI {

//------------------------------------------------------------------------
class MultiStateButton : public CControl
{
public:
	MultiStateButton (const CRect& size);
	~MultiStateButton ();

	void draw (CDrawContext*) override;
	void onMouseDownEvent (MouseDownEvent& event) override;

	CLASS_METHODS_NOCOPY (CMultiStateButton, CControl)
};

//------------------------------------------------------------------------
struct MultiStateButtonCreator : ViewCreatorAdapter
{
	MultiStateButtonCreator ();
	IdStringPtr getViewName () const override;
	IdStringPtr getBaseViewName () const override;
	UTF8StringPtr getDisplayName () const override;
	CView* create (const UIAttributes& attributes,
	               const IUIDescription* description) const override;
};

//------------------------------------------------------------------------
} // VSTGUI
