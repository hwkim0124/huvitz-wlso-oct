#include "pch.h"
#include "OpticDiscSegmenter.h"
#include "OpticDiscSegmFrame.h"
#include "MacularSegmFrame.h"

#include "cpp_util.h"
#include "ret_segm.h"

using namespace semt_retina;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct OpticDiscSegmenter::OpticDiscSegmenterImpl
{
	OpticDiscSegmenterImpl()
	{
	}
};


OpticDiscSegmenter::OpticDiscSegmenter(RetinaSegmFrame* frame) :
	d_ptr(make_unique<OpticDiscSegmenterImpl>()), RetinaSegmenter(frame)
{

}


semt_retina::OpticDiscSegmenter::~OpticDiscSegmenter() = default;
semt_retina::OpticDiscSegmenter::OpticDiscSegmenter(OpticDiscSegmenter&& rhs) = default;
OpticDiscSegmenter& semt_retina::OpticDiscSegmenter::operator=(OpticDiscSegmenter&& rhs) = default;


bool semt_retina::OpticDiscSegmenter::segment(bool angio)
{
	auto frame = (OpticDiscSegmFrame*)retinaSegmFrame();
	if (!frame->isImageSource()) {
		return false;
	}

	resetAlgorithms();

	auto* resam = bscanResampler();
	auto* crta = retinaSegmCriteria();
	auto& image = frame->bscanImage();
	auto index = frame->bscanIndex();

	if (!resam->runResampling(image, angio)) {
		return false;
	}
	if (!resam->checkRetinaSegmentable()) {
		return false;
	}
	auto* pipe = retinaInferPipeline();
	if (!pipe->inferProbabilityMaps()) {
		return false;
	}

	crta->enableSampleDimensions();
	auto* band = retinaBandExtractor();
	if (!band->estimateHorizontalBounds()) {
		return false;
	}
	if (!band->detectInnerRetinaBoundary()) {
		return false;
	}
	if (!band->detectOuterRetinaBoundary()) {
		return false;
	}
	if (!band->detectOpticNerveHeadRegion()) {
		return false;
	}

	auto* binn = boundaryINN();
	if (!binn->detectBoundary()) {
		return false;
	}
	auto* bout = boundaryOUT();
	if (!bout->detectBoundary()) {
		return false;
	}

	auto* bilm = boundaryILM();
	if (!bilm->detectBoundary()) {
		return false;
	}

	auto* bonl = boundaryONL();
	if (!bonl->detectBoundary()) {
		return false;
	}

	if (!band->adjustOpticNerveDiscMargins()) {
		return false;
	}

	auto* bnfl = boundaryNFL();
	if (!bnfl->detectBoundary()) {
		return false;
	}

	auto* bios = boundaryIOS();
	if (!bios->detectBoundary()) {
		return false;
	}
	auto* bbrm = boundaryBRM();
	if (!bbrm->detectBoundary()) {
		return false;
	}
	auto* brpe = boundaryRPE();
	if (!brpe->detectBoundary()) {
		return false;
	}

	auto* bopl = boundaryOPL();
	if (!bopl->detectBoundary()) {
		return false;
	}

	auto* bipl = boundaryIPL();
	if (!bipl->detectBoundary()) {
		return false;
	}

	auto* bgcl = boundaryGCL();
	if (!bgcl->detectBoundary()) {
		return false;
	}

	crta->enableSourceDimensions();
	band->upscaleToSourceDimensions();

	bios->reconstructLayer();
	bbrm->reconstructLayer();
	brpe->reconstructLayer();

	bopl->reconstructLayer();
	bipl->reconstructLayer();
	bnfl->reconstructLayer();
	bgcl->reconstructLayer();

	bilm->reconstructLayer();

	if (band->isNerveHeadRangeValid()) {
		auto* onhm = onhMorphometrics();
		onhm->accumulateDiscRimVoxels();
		onhm->accumulateDiscCupVoxels();
	}
	return true;
}


void semt_retina::OpticDiscSegmenter::resetAlgorithms(void)
{
	setBscanResampler(new BscanResampler(this));
	setRetinaBandExtractor(new RetinaBandExtractor(this));
	setRetinaInferPipeline(new RetinaInferPipeline(this));
	setRetinaSegmCriteria(new RetinaSegmCriteria(this));
	setONHMorphometrics(new ONHMorphometrics(this));

	setBoundaryILM(new BoundaryILM(this));
	setBoundaryNFL(new BoundaryNFL(this));
	setBoundaryGCL(new BoundaryGCL(this));
	setBoundaryIPL(new BoundaryIPL(this));
	setBoundaryOPL(new BoundaryOPL(this));
	setBoundaryONL(new BoundaryONL(this));
	setBoundaryIOS(new BoundaryIOS(this));
	setBoundaryRPE(new BoundaryRPE(this));
	setBoundaryBRM(new BoundaryBRM(this));

	setBoundaryINN(new BoundaryINN(this));
	setBoundaryOUT(new BoundaryOUT(this));
	return;
}



OpticDiscSegmenter::OpticDiscSegmenterImpl& semt_retina::OpticDiscSegmenter::impl(void) const
{
	return *d_ptr;
}


