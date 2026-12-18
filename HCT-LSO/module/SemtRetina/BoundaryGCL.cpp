#include "pch.h"
#include "BoundaryGCL.h"
#include "RetinaSegmenter.h"

using namespace semt_retina;
using namespace std;


namespace
{
	// -1 where either boundary is missing.
	vector<int> midpointYs(const vector<int>& upps, const vector<int>& lows)
	{
		auto mids = vector<int>(upps.size(), -1);

		for (size_t i = 0; i < upps.size() && i < lows.size(); i++) {
			if (upps[i] >= 0 && lows[i] >= 0) {
				mids[i] = (upps[i] + lows[i]) / 2;
			}
		}
		return mids;
	}
}


struct BoundaryGCL::BoundaryGCLImpl
{
	BoundaryGCLImpl()
	{
	}
};


BoundaryGCL::BoundaryGCL(RetinaSegmenter* segm) :
	d_ptr(make_unique<BoundaryGCLImpl>()), RetinaBoundary(segm)
{
}


semt_retina::BoundaryGCL::~BoundaryGCL() = default;
semt_retina::BoundaryGCL::BoundaryGCL(BoundaryGCL&& rhs) = default;
BoundaryGCL& semt_retina::BoundaryGCL::operator=(BoundaryGCL&& rhs) = default;


bool semt_retina::BoundaryGCL::detectBoundary(void)
{
	auto* segm = retinaSegmenter();
	auto* bnfl = segm->boundaryNFL();
	auto* bipl = segm->boundaryIPL();

	this->sampleYs() = midpointYs(bnfl->sampleYs(), bipl->sampleYs());
	this->sourceYs() = midpointYs(bnfl->sourceYs(), bipl->sourceYs());
	return true;
}

bool semt_retina::BoundaryGCL::reconstructLayer(void)
{
	// NFL and IPL have been refined at source size by now.
	auto* segm = retinaSegmenter();
	auto* bnfl = segm->boundaryNFL();
	auto* bipl = segm->boundaryIPL();

	this->sourceYs() = midpointYs(bnfl->sourceYs(), bipl->sourceYs());
	return true;
}


BoundaryGCL::BoundaryGCLImpl& semt_retina::BoundaryGCL::impl(void) const
{
	return *d_ptr;
}
