#include "pch.h"
#include "OpticDiscSegmFrame.h"
#include "OpticDiscSegmenter.h"

#include "cpp_util.h"
#include "ret_segm.h"

using namespace semt_retina;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct OpticDiscSegmFrame::OpticDiscSegmFrameImpl
{
	OpticDiscSegmFrameImpl()
	{
	}
};


OpticDiscSegmFrame::OpticDiscSegmFrame() :
	d_ptr(make_unique<OpticDiscSegmFrameImpl>())
{
}


semt_retina::OpticDiscSegmFrame::~OpticDiscSegmFrame() = default;
semt_retina::OpticDiscSegmFrame::OpticDiscSegmFrame(OpticDiscSegmFrame&& rhs) = default;
OpticDiscSegmFrame& semt_retina::OpticDiscSegmFrame::operator=(OpticDiscSegmFrame&& rhs) = default;


bool semt_retina::OpticDiscSegmFrame::segmentLayers(bool angio)
{
	resetRetinaSegmenter();

	auto* segm = opticDiscSegmenter();
	if (!segm->segment(angio)) {
		return false;
	}
	return true;
}


void semt_retina::OpticDiscSegmFrame::resetRetinaSegmenter()
{
	setRetinaSegmenter(new OpticDiscSegmenter(this));
	return;
}


OpticDiscSegmenter* semt_retina::OpticDiscSegmFrame::opticDiscSegmenter() const
{
	auto ptr = (OpticDiscSegmenter*)retinaSegmenter();
	return ptr;
}


OpticDiscSegmFrame::OpticDiscSegmFrameImpl& semt_retina::OpticDiscSegmFrame::impl(void) const
{
	return *d_ptr;
}
