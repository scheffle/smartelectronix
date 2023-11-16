#pragma once

#include "CyanideAlgo.h"
#include "vstgui/lib/cview.h"
#include "vstgui/lib/cvstguitimer.h"
#include <vector>
#include <future>

//------------------------------------------------------------------------
namespace SmartElectronix {

class CPreview : public VSTGUI::CView
{
public:
	CPreview ();

	bool removed (CView* parent) override;
	void setViewSize (const VSTGUI::CRect& rect, bool invalid = true) override;
	void draw (VSTGUI::CDrawContext* pDC) override;

	void dataSetChanged (const SplinePointDataSet& dataSet);

private:
	static constexpr auto X_PAD = 8;
	static constexpr auto Y_PAD = 8;

	void fillsine ();

	std::vector<float> sinarray;
	std::vector<float> tmparray;

	Shaper<float> shaper;

	using FutureDataArray = std::future<Shaper<float>::DataArray>;
	FutureDataArray futureData;
	std::atomic<uint64_t> futureToken {};
	VSTGUI::SharedPointer<VSTGUI::CVSTGUITimer> timer;
};

//------------------------------------------------------------------------
} // SmartElectronix
