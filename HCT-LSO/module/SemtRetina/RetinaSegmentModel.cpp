#include "pch.h"
#include "RetinaSegmentModel.h"
#include "RetinaOrtBackend.h"
#include "retina_layer_model_api.h"

#include <atomic>
#include <functional>
#include <mutex>

#include "cpp_util.h"
#include "ret_segm.h"

using namespace semt_retina;
using namespace cpp_util;
using namespace std;
using namespace cv;


struct RetinaSegmentModel::RetinaSegmentModelImpl
{
    bool initialized = false;
    bool useOrtBackend = false;
    std::mutex mutexLock;

    RetinaSegmentModelImpl()
    {
        initializeRetinaSegmentModelImpl();
    }

    void initializeRetinaSegmentModelImpl()
    {
        initialized = false;
    }
};


// Direct initialization of static smart pointer.
std::unique_ptr<RetinaSegmentModel::RetinaSegmentModelImpl> RetinaSegmentModel::d_ptr(new RetinaSegmentModelImpl());

RetinaSegmentModel::RetinaSegmentModel()
{
}


RetinaSegmentModel::~RetinaSegmentModel()
{
}


bool RetinaSegmentModel::initializeNetwork()
{
    if (isInitialized()) {
        return true;
    }

    impl().initialized = false;

    // GPU first; the OpenVINO runtime stays as the CPU path.
    impl().useOrtBackend = RetinaOrtBackend::instance().load();
    if (!impl().useOrtBackend) {
        RlmStatus status = RlmInitializeNetwork();
        if (status != RLM_STATUS_OK) {
            LogD() << "Retina layer model initialization failed";
            return false;
        }
    }
    
    impl().initialized = true;
    LogD() << "Retina layer model initialized, " << (impl().useOrtBackend ? "ONNX Runtime CUDA" : "OpenVINO CPU");
    return true;
}


bool RetinaSegmentModel::isInitialized()
{
    return impl().initialized;
}

bool semt_retina::RetinaSegmentModel::runInference(const unsigned char* bscan, int width, int height, float* probs)
{
    unique_lock<mutex> lock(impl().mutexLock);
    if (impl().useOrtBackend) {
        return RetinaOrtBackend::instance().infer(bscan, width, height, probs);
    }
    // RlmStatus status = RlmInferRetinaBscan(static_cast<const void*>(bscan), width, height, 1, probs, nullptr);
    
    RlmStatus status;
    if (width <= inputWidthS()) {
		status = RlmInferRetinaBscanS(static_cast<const void*>(bscan), width, height, 1, probs, nullptr);
    }
    else {
		status = RlmInferRetinaBscanM(static_cast<const void*>(bscan), width, height, 1, probs, nullptr);
    }

    if (status != RLM_STATUS_OK) {
        return false;
    }
    return true;
}

int semt_retina::RetinaSegmentModel::inputWidthS(void)
{
    return RLM_INPUT_WIDTH_S;
}

int semt_retina::RetinaSegmentModel::inputWidthM(void)
{
    return RLM_INPUT_WIDTH_M;
}

int semt_retina::RetinaSegmentModel::inputHeightS(void)
{
    return RLM_INPUT_HEIGHT_S;
}

int semt_retina::RetinaSegmentModel::inputHeightM(void)
{
    return RLM_INPUT_HEIGHT_M;
}

int semt_retina::RetinaSegmentModel::outputWidthS(void)
{
    return RLM_OUTPUT_WIDTH_S;
}

int semt_retina::RetinaSegmentModel::outputWidthM(void)
{
    return RLM_OUTPUT_WIDTH_M;
}

int semt_retina::RetinaSegmentModel::outputHeightS(void)
{
    return RLM_OUTPUT_HEIGHT_S;
}

int semt_retina::RetinaSegmentModel::outputHeightM(void)
{
    return RLM_OUTPUT_HEIGHT_M;
}

int semt_retina::RetinaSegmentModel::numberOfClasses(void)
{
    return RLM_NUM_CLASSES;
}

int semt_retina::RetinaSegmentModel::outputProbMapSizeS(void)
{
    return RLM_OUTPUT_PROBS_SIZE_S;
}

int semt_retina::RetinaSegmentModel::outputProbMapSizeM(void)
{
    return RLM_OUTPUT_PROBS_SIZE_M;
}

int semt_retina::RetinaSegmentModel::classIndexVitreous(void)
{
    return RLM_CLASS_VITREOUS;
}

int semt_retina::RetinaSegmentModel::classIndexRnfl(void)
{
    return RLM_CLASS_RNFL;
}

int semt_retina::RetinaSegmentModel::classIndexIplOpl(void)
{
    return RLM_CLASS_IPL_OPL;
}

int semt_retina::RetinaSegmentModel::classIndexOnl(void)
{
    return RLM_CLASS_ONL;
}

int semt_retina::RetinaSegmentModel::classIndexRpe(void)
{
    return RLM_CLASS_RPE;
}

int semt_retina::RetinaSegmentModel::classIndexChoroid(void)
{
    return RLM_CLASS_CHOROID;
}

int semt_retina::RetinaSegmentModel::classIndexSclera(void)
{
    return RLM_CLASS_SCLERA;
}

int semt_retina::RetinaSegmentModel::classIndexDiscHead(void)
{
    return RLM_CLASS_DISC_HEAD;
}

RetinaSegmentModel::RetinaSegmentModelImpl& RetinaSegmentModel::impl()
{
    return *d_ptr;
}