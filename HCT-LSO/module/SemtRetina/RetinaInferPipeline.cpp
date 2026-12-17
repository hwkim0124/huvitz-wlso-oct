#include "pch.h"
#include "RetinaInferPipeline.h"
#include "RetinaSegmenter.h"
#include "RetinaSegmentModel.h"
#include "SegmBufferPool.h"

#include "cpp_util.h"
#include "ret_segm.h"

#include <algorithm>
#include <utility>

using namespace semt_retina;
using namespace ret_segm;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct RetinaInferPipeline::RetinaInferPipelineImpl
{
	const RetinaSegmenter* segm = nullptr;

	// Image-sized, so they come from the thread's buffer pool.
	SegmBufferVector<float> probMaps;
	SegmBufferVector<int> indices;
	int map_width = 0;
	int map_height = 0;

	RetinaInferPipelineImpl()
	{
	}
};


RetinaInferPipeline::RetinaInferPipeline(RetinaSegmenter* segm) :
	d_ptr(make_unique<RetinaInferPipelineImpl>())
{
	impl().segm = segm;
}


semt_retina::RetinaInferPipeline::~RetinaInferPipeline() = default;
semt_retina::RetinaInferPipeline::RetinaInferPipeline(RetinaInferPipeline&& rhs) = default;
RetinaInferPipeline& semt_retina::RetinaInferPipeline::operator=(RetinaInferPipeline&& rhs) = default;


bool semt_retina::RetinaInferPipeline::inferProbabilityMaps(void)
{
	if (!RetinaSegmentModel::isInitialized()) {
		return false;
	}

	auto* segm = impl().segm;
	auto* resa = segm->bscanResampler();
	auto* image = resa->imageSample();

	int width = image->getWidth();
	int height = image->getHeight();

	int input_w = (resa->isAngio() ? RetinaSegmentModel::inputWidthS() : RetinaSegmentModel::inputWidthM());
	int input_h = (resa->isAngio() ? RetinaSegmentModel::inputHeightS() : RetinaSegmentModel::inputHeightM());
	int n_class = RetinaSegmentModel::numberOfClasses();

	// The sample has the network's size with the current models, and a resize would only copy.
	const bool sameSize = (width == input_w && height == input_h && image->getCvMatConst().isContinuous());

	CvImage input;
	if (sameSize) {
		input.getCvMat() = image->getCvMatConst();
	}
	else {
		cv::resize(image->getCvMatConst(), input.getCvMat(), Size(input_w, input_h), 0.0, 0.0, INTER_AREA);
	}

	int map_size = (resa->isAngio() ? RetinaSegmentModel::outputProbMapSizeS() : RetinaSegmentModel::outputProbMapSizeM());
	auto probs = SegmBufferVector<float>(map_size);

	auto* p_data = input.getCvMatConst().data;
	float* p_prob = probs.data();
	
	if (!RetinaSegmentModel::runInference(p_data, input_w, input_h, p_prob)) {
		return false;
	}

	SegmBufferVector<float> output;
	if (sameSize) {
		output = std::move(probs);
	}
	else {
		cv::Mat src(input_h, input_w, CV_MAKETYPE(CV_32F, n_class), const_cast<float*>(p_prob));
		cv::Mat dst;

		cv::resize(src, dst, cv::Size(width, height), 0.0, 0.0, INTER_LINEAR);
		if (dst.isContinuous()) {
			output.assign((float*)dst.datastart, (float*)dst.dataend);
		}
		else {
			for (int i = 0; i < dst.rows; ++i) {
				const float* row_ptr = dst.ptr<float>(i);
				output.insert(output.end(), row_ptr, row_ptr + dst.cols * n_class);
			}
		}
	}

	impl().map_width = width;
	impl().map_height = height;
	impl().probMaps = std::move(output);

	auto indice = SegmBufferVector<int>(width * height, 0);
	auto* vits = probMapVitreous();
	auto* rnfl = probMapRnfl();
	auto* iopl = probMapIplOpl();
	auto* onls = probMapOnl();
	auto* rpes = probMapRpe();
	auto* chrs = probMapChoroid();
	auto* scls = probMapSclera();
	auto* head = probMapDiscHead();

	const int NUM_CLASSES = RetinaSegmentModel::numberOfClasses();
	for (int i = 0; i < (width * height); i++) {
		float pvals[8] = {vits[i], rnfl[i], iopl[i], onls[i], rpes[i], chrs[i], scls[i], head[i]};
		auto max_idx = 0;
		auto max_val = pvals[0];
		for (int j = 1; j < NUM_CLASSES; j++) {
			if (pvals[j] > max_val) {
				max_val = pvals[j];
				max_idx = j;
			}
		}
		indice[i] = max_idx;
	}
    impl().indices = std::move(indice);
	return true;
}

int semt_retina::RetinaInferPipeline::probMapWidth(void) const
{
	auto width = impl().map_width;
	return width;
}

int semt_retina::RetinaInferPipeline::probMapHeight(void) const
{
	auto height = impl().map_height;
	return height;
}

const float* semt_retina::RetinaInferPipeline::probMapVitreous(void) const
{
	auto index = RetinaSegmentModel::classIndexVitreous();
	auto width = probMapWidth();
	auto height = probMapHeight();
	auto* p = impl().probMaps.data() + index * width * height;
	return p;
}

const float* semt_retina::RetinaInferPipeline::probMapRnfl(void) const
{
	auto index = RetinaSegmentModel::classIndexRnfl();
	auto width = probMapWidth();
	auto height = probMapHeight();
	auto* p = impl().probMaps.data() + index * width * height;
	return p;
}

const float* semt_retina::RetinaInferPipeline::probMapIplOpl(void) const
{
	auto index = RetinaSegmentModel::classIndexIplOpl();
	auto width = probMapWidth();
	auto height = probMapHeight();
	auto* p = impl().probMaps.data() + index * width * height;
	return p;
}

const float* semt_retina::RetinaInferPipeline::probMapOnl(void) const
{
	auto index = RetinaSegmentModel::classIndexOnl();
	auto width = probMapWidth();
	auto height = probMapHeight();
	auto* p = impl().probMaps.data() + index * width * height;
	return p;
}

const float* semt_retina::RetinaInferPipeline::probMapRpe(void) const
{
	auto index = RetinaSegmentModel::classIndexRpe();
	auto width = probMapWidth();
	auto height = probMapHeight();
	auto* p = impl().probMaps.data() + index * width * height;
	return p;
}

const float* semt_retina::RetinaInferPipeline::probMapChoroid(void) const
{
	auto index = RetinaSegmentModel::classIndexChoroid();
	auto width = probMapWidth();
	auto height = probMapHeight();
	auto* p = impl().probMaps.data() + index * width * height;
	return p;
}

const float* semt_retina::RetinaInferPipeline::probMapSclera(void) const
{
	auto index = RetinaSegmentModel::classIndexSclera();
	auto width = probMapWidth();
	auto height = probMapHeight();
	auto* p = impl().probMaps.data() + index * width * height;
	return p;
}

const float* semt_retina::RetinaInferPipeline::probMapDiscHead(void) const
{
	auto index = RetinaSegmentModel::classIndexDiscHead();
	auto width = probMapWidth();
	auto height = probMapHeight();
	auto* p = impl().probMaps.data() + index * width * height;
	return p;
}

const int* semt_retina::RetinaInferPipeline::classIndices(void) const
{
	auto* p = impl().indices.data();
	return p;
}

RetinaInferPipeline::RetinaInferPipelineImpl& semt_retina::RetinaInferPipeline::impl(void) const
{
	return *d_ptr;
}
