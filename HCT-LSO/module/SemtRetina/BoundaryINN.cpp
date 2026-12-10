#include "pch.h"
#include "BoundaryINN.h"
#include "RetinaSegmenter.h"

#include "cpp_util.h"
#include "ret_segm.h"

using namespace semt_retina;
using namespace ret_segm;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct BoundaryINN::BoundaryINNImpl
{
	BoundaryINNImpl()
	{
	}
};


BoundaryINN::BoundaryINN(RetinaSegmenter* segm) :
	d_ptr(make_unique<BoundaryINNImpl>()), RetinaBoundary(segm)
{
}


semt_retina::BoundaryINN::~BoundaryINN() = default;
semt_retina::BoundaryINN::BoundaryINN(BoundaryINN&& rhs) = default;
BoundaryINN& semt_retina::BoundaryINN::operator=(BoundaryINN&& rhs) = default;


bool semt_retina::BoundaryINN::detectBoundary(void)
{
	auto* segm = retinaSegmenter();
	auto* band = segm->retinaBandExtractor();
	auto inns = band->innerYsFull();

	this->sampleYs() = inns;

	if (!resizeToMatchSource()) {
		return false;
	}
	return true;
}


bool semt_retina::BoundaryINN::resizeToMatchSource(void)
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

BoundaryINN::BoundaryINNImpl& semt_retina::BoundaryINN::impl(void) const
{
	return *d_ptr;
}