#include "pch.h"
#include "RetinaSegmenter.h"
#include "RetinaSegmFrame.h"

#include "cpp_util.h"
#include "ret_segm.h"

using namespace semt_retina;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct RetinaSegmenter::RetinaSegmenterImpl
{
	const RetinaSegmFrame* frame = nullptr;

	unique_ptr<BscanResampler> resampler;
	unique_ptr<RetinaBandExtractor> extractor;
	unique_ptr<RetinaInferPipeline> pipeline;
	unique_ptr<RetinaSegmCriteria> criteria;
	unique_ptr<ONHMorphometrics> onhMetrics;

	unique_ptr<BoundaryILM> boundILM;
	unique_ptr<BoundaryNFL> boundNFL;
	unique_ptr<BoundaryGCL> boundGCL;
	unique_ptr<BoundaryIPL> boundIPL;
	unique_ptr<BoundaryOPL> boundOPL;
	unique_ptr<BoundaryONL> boundONL;
	unique_ptr<BoundaryIOS> boundIOS;
	unique_ptr<BoundaryRPE> boundRPE;
	unique_ptr<BoundaryBRM> boundBRM;

	unique_ptr<BoundaryINN> boundINN;
	unique_ptr<BoundaryOUT> boundOUT;

	RetinaSegmenterImpl()
	{
	}
};


RetinaSegmenter::RetinaSegmenter(RetinaSegmFrame* frame) :
	d_ptr(make_unique<RetinaSegmenterImpl>())
{
	impl().frame = frame;
}


semt_retina::RetinaSegmenter::~RetinaSegmenter() = default;
semt_retina::RetinaSegmenter::RetinaSegmenter(RetinaSegmenter&& rhs) = default;
RetinaSegmenter& semt_retina::RetinaSegmenter::operator=(RetinaSegmenter&& rhs) = default;


const RetinaSegmFrame* semt_retina::RetinaSegmenter::retinaSegmFrame(void) const
{
	auto* ptr = impl().frame;
	return ptr;
}

BscanResampler* semt_retina::RetinaSegmenter::bscanResampler(void) const
{
	return impl().resampler.get();
}

RetinaBandExtractor* semt_retina::RetinaSegmenter::retinaBandExtractor(void) const
{
	return impl().extractor.get();
}

RetinaInferPipeline* semt_retina::RetinaSegmenter::retinaInferPipeline(void) const
{
	return impl().pipeline.get();
}

RetinaSegmCriteria* semt_retina::RetinaSegmenter::retinaSegmCriteria(void) const
{
	return impl().criteria.get();
}

ONHMorphometrics* semt_retina::RetinaSegmenter::onhMorphometrics(void) const
{
	return impl().onhMetrics.get();
}

BoundaryILM* semt_retina::RetinaSegmenter::boundaryILM(void) const
{
	return impl().boundILM.get();
}

BoundaryNFL* semt_retina::RetinaSegmenter::boundaryNFL(void) const
{
	return impl().boundNFL.get();
}

BoundaryGCL* semt_retina::RetinaSegmenter::boundaryGCL(void) const
{
	return impl().boundGCL.get();
}

BoundaryIPL* semt_retina::RetinaSegmenter::boundaryIPL(void) const
{
	return impl().boundIPL.get();
}

BoundaryOPL* semt_retina::RetinaSegmenter::boundaryOPL(void) const
{
	return impl().boundOPL.get();
}

BoundaryONL* semt_retina::RetinaSegmenter::boundaryONL(void) const
{
	return impl().boundONL.get();
}

BoundaryIOS* semt_retina::RetinaSegmenter::boundaryIOS(void) const
{
	return impl().boundIOS.get();
}

BoundaryRPE* semt_retina::RetinaSegmenter::boundaryRPE(void) const
{
	return impl().boundRPE.get();
}

BoundaryBRM* semt_retina::RetinaSegmenter::boundaryBRM(void) const
{
	return impl().boundBRM.get();
}

BoundaryINN* semt_retina::RetinaSegmenter::boundaryINN(void) const
{
	return impl().boundINN.get();
}

BoundaryOUT* semt_retina::RetinaSegmenter::boundaryOUT(void) const
{
	return impl().boundOUT.get();
}

void semt_retina::RetinaSegmenter::setBscanResampler(BscanResampler* p)
{
	impl().resampler = move(unique_ptr<BscanResampler>(p));
	return;
}

void semt_retina::RetinaSegmenter::setRetinaBandExtractor(RetinaBandExtractor* p)
{
	impl().extractor = move(unique_ptr<RetinaBandExtractor>(p));
	return;
}

void semt_retina::RetinaSegmenter::setRetinaInferPipeline(RetinaInferPipeline* p)
{
	impl().pipeline = move(unique_ptr<RetinaInferPipeline>(p));
	return;
}

void semt_retina::RetinaSegmenter::setRetinaSegmCriteria(RetinaSegmCriteria* p)
{
	impl().criteria = move(unique_ptr<RetinaSegmCriteria>(p));
	return;
}

void semt_retina::RetinaSegmenter::setONHMorphometrics(ONHMorphometrics* p)
{
	impl().onhMetrics = move(unique_ptr<ONHMorphometrics>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryILM(BoundaryILM* p)
{
	impl().boundILM = move(unique_ptr<BoundaryILM>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryNFL(BoundaryNFL* p)
{
	impl().boundNFL = move(unique_ptr<BoundaryNFL>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryGCL(BoundaryGCL* p)
{
	impl().boundGCL = move(unique_ptr<BoundaryGCL>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryIPL(BoundaryIPL* p)
{
	impl().boundIPL = move(unique_ptr<BoundaryIPL>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryOPL(BoundaryOPL* p)
{
	impl().boundOPL = move(unique_ptr<BoundaryOPL>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryONL(BoundaryONL* p)
{
	impl().boundONL = move(unique_ptr<BoundaryONL>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryIOS(BoundaryIOS* p)
{
	impl().boundIOS = move(unique_ptr<BoundaryIOS>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryRPE(BoundaryRPE* p)
{
	impl().boundRPE = move(unique_ptr<BoundaryRPE>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryBRM(BoundaryBRM* p)
{
	impl().boundBRM = move(unique_ptr<BoundaryBRM>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryINN(BoundaryINN* p)
{
	impl().boundINN = move(unique_ptr<BoundaryINN>(p));
	return;
}

void semt_retina::RetinaSegmenter::setBoundaryOUT(BoundaryOUT* p)
{
	impl().boundOUT = move(unique_ptr<BoundaryOUT>(p));
	return;
}

RetinaSegmenter::RetinaSegmenterImpl& semt_retina::RetinaSegmenter::impl(void) const
{
	return *d_ptr;
}


