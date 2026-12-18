#include "pch.h"
#include "RetinaSegmFrame.h"
#include "RetinaSegmenter.h"

#include "cpp_util.h"
#include "ret_segm.h"

using namespace semt_retina;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct RetinaSegmFrame::RetinaSegmFrameImpl
{
	OctScanImage image;
	unique_ptr<RetinaSegmenter> segm;

	RetinaSegmFrameImpl()
	{
	}
};


RetinaSegmFrame::RetinaSegmFrame() :
	d_ptr(make_unique<RetinaSegmFrameImpl>())
{
}


semt_retina::RetinaSegmFrame::~RetinaSegmFrame() = default;
semt_retina::RetinaSegmFrame::RetinaSegmFrame(RetinaSegmFrame&& rhs) = default;
RetinaSegmFrame& semt_retina::RetinaSegmFrame::operator=(RetinaSegmFrame&& rhs) = default;

void semt_retina::RetinaSegmFrame::setBscanImage(const unsigned char* bits, int width, int height, float range, int index)
{
	impl().image.setup(bits, width, height);
	impl().image.setRangeX(range);
	impl().image.setIndex(index);
}

void semt_retina::RetinaSegmFrame::setBscanImage(OctScanImage image)
{
	impl().image = image;
}

void semt_retina::RetinaSegmFrame::setBscanIndex(int index)
{
	impl().image.setIndex(index);
}

bool semt_retina::RetinaSegmFrame::isImageSource(void) const
{
	bool flag = impl().image.isEmpty() == false;
	return flag;
}

int semt_retina::RetinaSegmFrame::bscanIndex(void) const
{
	auto index = impl().image.getIndex();
	return index;
}

float semt_retina::RetinaSegmFrame::scanRangeXmm(void) const
{
	auto range = impl().image.getRangeX();
	return range;
}

const OctScanImage& semt_retina::RetinaSegmFrame::bscanImage(void) const
{
	return impl().image;
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryILM(void) const
{
	auto* p = impl().segm->boundaryILM();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryNFL(void) const
{
	auto* p = impl().segm->boundaryNFL();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryGCL(void) const
{
	auto* p = impl().segm->boundaryGCL();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryIPL(void) const
{
	auto* p = impl().segm->boundaryIPL();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryOPL(void) const
{
	auto* p = impl().segm->boundaryOPL();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryONL(void) const
{
	auto* p = impl().segm->boundaryONL();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryIOS(void) const
{
	auto* p = impl().segm->boundaryIOS();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryRPE(void) const
{
	auto* p = impl().segm->boundaryRPE();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryBRM(void) const
{
	auto* p = impl().segm->boundaryBRM();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryINN(void) const
{
	auto* p = impl().segm->boundaryINN();
	return p->sourceYs();
}

const std::vector<int>& semt_retina::RetinaSegmFrame::boundaryOUT(void) const
{
	auto* p = impl().segm->boundaryOUT();
	return p->sourceYs();
}

const int semt_retina::RetinaSegmFrame::onhDiscMarginMinX(void) const
{
	auto* p = impl().segm->onhMorphometrics();
	auto v = p->discMarginMinX();
	return v;
}

const int semt_retina::RetinaSegmFrame::onhDiscMarginMaxX(void) const
{
	auto* p = impl().segm->onhMorphometrics();
	auto v = p->discMarginMaxX();
	return v;
}

const int semt_retina::RetinaSegmFrame::onhCupOpeningMinX(void) const
{
	auto* p = impl().segm->onhMorphometrics();
	auto v = p->cupOpeningMinX();
	return v;
}

const int semt_retina::RetinaSegmFrame::onhCupOpeningMaxX(void) const
{
	auto* p = impl().segm->onhMorphometrics();
	auto v = p->cupOpeningMaxX();
	return v;
}

const int semt_retina::RetinaSegmFrame::onhDiscRimVoxelCount(void) const
{
	auto* p = impl().segm->onhMorphometrics();
	auto v = p->discRimVoxelCount();
	return v;
}

const int semt_retina::RetinaSegmFrame::onhDiscCupVoxelCount(void) const
{
	auto* p = impl().segm->onhMorphometrics();
	auto v = p->discCupVoxelCount();
	return v;
}

const bool semt_retina::RetinaSegmFrame::isONHDiscRegionDetected(void) const
{
	auto* p = impl().segm->onhMorphometrics();
	auto v = p->isDiscMarginRangeValid();
	return v;
}

const bool semt_retina::RetinaSegmFrame::isONHCupRegionDetected(void) const
{
	auto* p = impl().segm->onhMorphometrics();
	auto v = p->isCupOpeningRangeValid();
	return v;
}

void semt_retina::RetinaSegmFrame::setRetinaSegmenter(RetinaSegmenter* segm)
{
	impl().segm = unique_ptr<RetinaSegmenter>(segm);
	return;
}


RetinaSegmenter* semt_retina::RetinaSegmFrame::retinaSegmenter() const
{
	auto ptr = impl().segm.get();
	return ptr;
}

RetinaSegmFrame::RetinaSegmFrameImpl& semt_retina::RetinaSegmFrame::impl(void) const
{
	return *d_ptr;
}
