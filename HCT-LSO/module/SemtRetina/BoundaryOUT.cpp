#include "pch.h"
#include "BoundaryOUT.h"
#include "RetinaSegmenter.h"

#include "cpp_util.h"
#include "ret_segm.h"

using namespace semt_retina;
using namespace ret_segm;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct BoundaryOUT::BoundaryOUTImpl
{
	BoundaryOUTImpl()
	{
	}
};


BoundaryOUT::BoundaryOUT(RetinaSegmenter* segm) :
	d_ptr(make_unique<BoundaryOUTImpl>()), RetinaBoundary(segm)
{
}


semt_retina::BoundaryOUT::~BoundaryOUT() = default;
semt_retina::BoundaryOUT::BoundaryOUT(BoundaryOUT&& rhs) = default;
BoundaryOUT& semt_retina::BoundaryOUT::operator=(BoundaryOUT&& rhs) = default;


bool semt_retina::BoundaryOUT::detectBoundary(void)
{
	auto* segm = retinaSegmenter();
	auto* band = segm->retinaBandExtractor();
	auto outs = band->outerYsFull();

	this->sampleYs() = outs;

	if (!resizeToMatchSource()) {
		return false;
	}
	return true;
}


bool semt_retina::BoundaryOUT::resizeToMatchSource(void)
{
	auto* segm = retinaSegmenter();
	auto* resa = segm->bscanResampler();

	auto src_w = resa->sampleWidth();
	auto src_h = resa->sampleHeight();
	auto dst_w = resa->sourceWidth();
	auto dst_h = resa->sourceHeight();

	auto path = this->sampleYs();
	auto outs = std::vector<int>(dst_w, -1);
	if (!resizeBoundaryPath(path, src_w, src_h, dst_w, dst_h, outs)) {
		return false;
	}

	this->sourceYs() = outs;
	return true;
}

BoundaryOUT::BoundaryOUTImpl& semt_retina::BoundaryOUT::impl(void) const
{
	return *d_ptr;
}