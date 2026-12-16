#include "pch.h"
#include "MacularSegmFrame.h"
#include "MacularSegmenter.h"
#include "SegmBufferPool.h"

#include "cpp_util.h"
#include "ret_segm.h"

using namespace semt_retina;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct MacularSegmFrame::MacularSegmFrameImpl
{
	MacularSegmFrameImpl()
	{
	}
};


MacularSegmFrame::MacularSegmFrame() :
	d_ptr(make_unique<MacularSegmFrameImpl>())
{
}


semt_retina::MacularSegmFrame::~MacularSegmFrame() = default;
semt_retina::MacularSegmFrame::MacularSegmFrame(MacularSegmFrame&& rhs) = default;
MacularSegmFrame& semt_retina::MacularSegmFrame::operator=(MacularSegmFrame&& rhs) = default;


bool semt_retina::MacularSegmFrame::segmentLayers(bool angio)
{
	// The large image buffers of this B-scan come from the thread's pool.
	SegmBufferPool::Use buffers;
	resetRetinaSegmenter();

	auto* segm = macularSegmenter();
	if (!segm->segment(angio)) {
		return false;
	}
	return true;
}


void semt_retina::MacularSegmFrame::resetRetinaSegmenter()
{
	setRetinaSegmenter(new MacularSegmenter(this));
	return;
}


MacularSegmenter* semt_retina::MacularSegmFrame::macularSegmenter() const
{
	auto ptr = (MacularSegmenter*)retinaSegmenter();
	return ptr;
}


MacularSegmFrame::MacularSegmFrameImpl& semt_retina::MacularSegmFrame::impl(void) const
{
	return *d_ptr;
}
