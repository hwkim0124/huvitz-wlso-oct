#include "pch.h"
#include "OclContext.h"
#include "OclKernel.h"
#include "OclTaskPlan.h"
#include "ChainSetup.h"
#include "AngioSetup.h"
#include "Resampler.h"


#include "sig_proc.h"

using namespace sig_chain;
using namespace sig_proc;


struct OclContext::OclContextImpl
{
	bool initiated;
	bool isDebugMode = false;
	OclTaskPlan* currTaskPlan;

	// Pre-filters of the frame in progress, taken from the full range options when its
	// execution starts: the background subtraction and the filters pass the spectra on from
	// one buffer to the next and have to agree on the route, while the options can be set at
	// any time.
	bool movingBackground = false;
	unsigned int movingHalfWindow = 0;
	bool flattenSpectra = false;
	unsigned int flattenHalfWindow = 0;

	cl_context clContext;
	cl_command_queue clQueue;
	std::vector<cl_device_id> clDeviceIds;

	cl_program clSubtractProgram;
	cl_kernel clSubtractKernel;
	cl_kernel clSubtractKernel2;
	cl_kernel clSubtractKernel3;
	cl_kernel clSubtractKernel4;
	cl_mem subtractBuffers[1];
	size_t subtractBufferSize;

	cl_program clResampleProgram;
	cl_kernel clResampleKernel;
	cl_mem resampleSplineBuffers[4];
	cl_mem resampleIndexBuffers[1];
	cl_mem resampleKValueBuffers[4];
	size_t resampleSplineBufferSize;
	size_t resampleIndexBufferSize;
	size_t resampleKValueBufferSize;

	cl_program clReductionProgram;
	cl_kernel clReductionRealKernel;
	cl_kernel clReductionImagKernel;

	cl_program clMagnitudeProgram;
	cl_kernel clMagnitudeKernel;
	cl_kernel clMagnitudeKernel2;

	cl_program clHistogramProgram;
	cl_kernel clHistogramKernel;

	cl_program clGrayScaleProgram;
	cl_kernel clGrayScaleOutputKernel;

	cl_program clAmplitudeProgram;
	cl_kernel clAmplitudeOutputKernel;

	cl_program clProjectionProgram;
	cl_kernel clProjectionKernel;

	cl_program clFullRangeProgram;
	cl_kernel clFullRangeMovingKernel;
	cl_kernel clFullRangeFlattenKernel;
	cl_kernel clFullRangeMaskKernel;
	cl_kernel clFullRangePhaseKernel;


	std::vector<OclTaskPlan> taskPlans;


	OclContextImpl() : initiated(false), currTaskPlan(NULL),
		subtractBuffers{ NULL }, 
		resampleSplineBuffers{ NULL }, resampleIndexBuffers{ NULL }, resampleKValueBuffers{ NULL }
	{
		clSubtractProgram = NULL;
		clSubtractKernel = NULL;
		clSubtractKernel2 = NULL;
		clSubtractKernel3 = NULL;
		clSubtractKernel4 = NULL;

		clResampleProgram = NULL;
		clResampleKernel = NULL;

		clReductionProgram = NULL;
		clReductionImagKernel = NULL;
		clReductionRealKernel = NULL;

		clMagnitudeProgram = NULL;
		clMagnitudeKernel = NULL;
		clMagnitudeKernel2 = NULL;

		clHistogramProgram = NULL;
		clHistogramKernel = NULL;

		clGrayScaleProgram = NULL;
		clGrayScaleOutputKernel = NULL;

		clAmplitudeProgram = NULL;
		clAmplitudeOutputKernel = NULL;

		clProjectionProgram = NULL;
		clProjectionKernel = NULL;

		clFullRangeProgram = NULL;
		clFullRangeMovingKernel = NULL;
		clFullRangeFlattenKernel = NULL;
		clFullRangeMaskKernel = NULL;
		clFullRangePhaseKernel = NULL;
	}
};


// Direct initialization of static smart pointer.
std::unique_ptr<OclContext::OclContextImpl> OclContext::d_ptr(new OclContextImpl());


OclContext::OclContext()
{
}


OclContext::~OclContext()
{
}


bool sig_chain::OclContext::initializeContext(void)
{
#ifndef _NCLFFT
	if (isInitiated()) {
		return true;
	}

	cl_int deviceType = CL_DEVICE_TYPE_GPU;
	cl_int deviceId = 0;
	cl_int platformId = 0;

	try {
		getImpl().clDeviceIds = initializeCL(deviceType, deviceId, platformId, getImpl().clContext, false);
	}
	catch (std::exception) {
		deviceId = -1;
		LogD() << "Failed to initialize OpenCL with gpu device!";
	}

	// Use CPU device platform as a fallback.
	if (deviceId < 0) {
		try {
			deviceType = CL_DEVICE_TYPE_CPU;
			getImpl().clDeviceIds = initializeCL(deviceType, deviceId, platformId, getImpl().clContext, false);
		}
		catch (std::exception) {
			LogD() << "Failed to initialize OpenCL with cpu device!";
			return false;
		}
	}

	getImpl().initiated = true;
#endif

	if (auto* p = OctScanOptions::getInstance(); p) {
		getImpl().isDebugMode = p->isDebugOutEnabled();
	}
	return true;
}


bool sig_chain::OclContext::isInitiated(void)
{
	return getImpl().initiated;
}


void sig_chain::OclContext::releaseContext(void)
{
	if (!isInitiated()) {
		return;
	}

	try
	{
		releaseTaskPlans();
		releaseKernels();
	}
	catch (std::exception) {
	}

	getImpl().initiated = false;
	return;
}


bool sig_chain::OclContext::prepareContext(void)
{
	if (!isInitiated()) {
		return false;
	}

	if (!prepareResamplingParameters()) {
		return false;
	}

	if (!prepareSubtractionParameters()) {
		return false;
	}

	return true;
}


bool sig_chain::OclContext::executeContext(OclTaskPlan* plan, const std::uint16_t* input, 
										std::uint8_t* output, std::uint8_t* laterals, float* output2)
{
	if (!isInitiated()) {
		return false;
	}

	if (plan == nullptr) {
		return false;
	}

	if (getImpl().isDebugMode) {
		StopWatch::start();
		LogD() << "Starting execution of Ocl context";
	}

	getImpl().movingBackground = false;
	getImpl().flattenSpectra = false;
	if (plan->useFullRangeDomain()) {
		OctFullRangeParam param;
		if (auto* p = OctScanOptions::getInstance(); p) {
			param = p->getFullRangeParam();
		}
		getImpl().movingBackground = (param.movingBackground != 0);
		getImpl().movingHalfWindow = (unsigned int)(param.movingBackgroundWindow / 2);
		getImpl().flattenSpectra = (param.axialFlatten != 0);
		getImpl().flattenHalfWindow = (unsigned int)(param.axialFlattenWindow / 2);
	}

	if (!performSpectrumDataCallback(plan, input)) {
		return false;
	}

	if (!performBackgroundSubtraction(plan, input)) {
		return false;
	}

	if (!performMovingBackground(plan)) {
		return false;
	}

	if (!performAxialFlattening(plan)) {
		return false;
	}

	if (!performResamplingInput(plan)) {
		return false;
	}

	if (!preparePhaseShiftParameters(plan)) {
		return false;
	}

	if (!performComplexSpectrumTransform(plan)) {
		return false;
	}

	if (!performZeroPaddingInput(plan)) {
		return false;
	}

	if (!performInverseTransform(plan)) {
		return false;
	}

	if (!performZeroPaddingOutput(plan)) {
		return false;
	}

	if (!performFixedNoiseReduction(plan)) {
		return false;
	}

	if (!performMagnitudeOfComplex(plan)) {
		return false;
	}

	if (!performMagnitudeHistogram(plan)) {
		return false;
	}

	performPhaseShiftOptimization(plan);

	if (!performAdaptiveGrayScale(plan, output)) {
		return false;
	}

	if (!performAxialProjection(plan, laterals)) {
		return false;
	}

	if (output2 != nullptr) {
		if (!performIntensityAmplitude(plan, output2)) {
			return false;
		}
	}

	if (getImpl().isDebugMode) {
		LogD() << "End of execution of Ocl context";
	}

	return true;
}


bool sig_chain::OclContext::performPhaseShiftOptimization(OclTaskPlan * plan)
{
	if (!plan->isTaskPlanForPreview()) {
		return true;
	}
	if (ChainSetup::useRefreshDispersionParams()) {
		return true;
	}

	auto* corr = ChainSetup::getPhaseCorrector();
	if (!ChainSetup::isDynamicDispersionCorrection()) {
		corr->clearPhaseShiftTargetCounts(true);
		return true;
	}

	auto preset1 = ChainSetup::getCurrentPhaseShiftOffset(0);
	auto preset2 = ChainSetup::getCurrentPhaseShiftOffset(1);
	auto quality = plan->indexOfImageQuality();

	if (corr->updateImageProcessedCount(quality)) {
		corr->clearPhaseShiftSignalQueues();

		auto index = 0;
		auto table = corr->getPhaseShiftDistanceTable(index);
		auto signal = 0.0;
		auto offset1 = corr->getPhaseShiftOffset1();
		auto offset2 = corr->getPhaseShiftOffset2();
		
		for (auto delta : table) {
			auto trial1 = delta + offset1;
			auto trial2 = 0.0 + offset2;

			if (delta == 0.0) {
				signal = plan->ratioOfImageSignal();
				corr->putPhaseShiftSignalResult(index, delta, signal);
			}
			else {
				ChainSetup::prepareDispersionCorrection(true, trial1, trial2);

				if (!preparePhaseShiftParameters(plan)) {
					return false;
				}

				if (!performComplexSpectrumTransform(plan)) {
					return false;
				}

				if (!performInverseTransform(plan)) {
					return false;
				}

				if (!performFixedNoiseReduction(plan)) {
					return false;
				}

				if (!performMagnitudeOfComplex(plan)) {
					return false;
				}

				if (!performMagnitudeHistogram(plan)) {
					return false;
				}

				signal = plan->ratioOfImageSignal();
				corr->putPhaseShiftSignalResult(index, delta, signal);
			}
		}

		corr->optimizePhaseShiftOffsets();
		offset1 = corr->getPhaseShiftOffset1();
		offset2 = corr->getPhaseShiftOffset2();
		ChainSetup::prepareDispersionCorrection(true, offset1, offset2);
	}
	return true;
}


OclTaskPlan * sig_chain::OclContext::requestTaskPlanForPreview(int dataLen, int batchSize)
{
	OclTaskPlan* plan = requestTaskPlan(dataLen, batchSize, true);

	if (plan != nullptr) {
		plan->isTaskPlanForPreview(true, true);
	}

	if (!plan->isInitiated()) {
		plan->initializeTaskPlan(dataLen, batchSize);
	}
	return plan;
}


OclTaskPlan * sig_chain::OclContext::requestTaskPlanForEnface(int dataLen, int batchSize)
{
	OclTaskPlan* plan = requestTaskPlan(dataLen, batchSize, true);

	if (plan != nullptr) {
		plan->isTaskPlanForEnface(true, true);
	}

	if (!plan->isInitiated()) {
		plan->initializeTaskPlan(dataLen, batchSize);
	}
	return plan;
}


OclTaskPlan * sig_chain::OclContext::requestTaskPlanForMeasure(int dataLen, int batchSize)
{
	OclTaskPlan* plan = requestTaskPlan(dataLen, batchSize, true);

	if (plan != nullptr) {
		plan->isTaskPlanForMeasure(true, true);
	}

	if (!plan->isInitiated()) {
		plan->initializeTaskPlan(dataLen, batchSize);
	}
	return plan;
}


OclTaskPlan * sig_chain::OclContext::getTaskPlanForPreview(int dataLen, int batchSize)
{
	for (OclTaskPlan& plan : d_ptr->taskPlans) {
		if (plan.isTaskPlanForPreview() && plan.isIdenticalDataLayout(dataLen, batchSize)) {
			return &plan;
		}
	}
	return nullptr;
}


OclTaskPlan * sig_chain::OclContext::getTaskPlanForEnface(int dataLen, int batchSize)
{
	for (OclTaskPlan& plan : d_ptr->taskPlans) {
		if (plan.isTaskPlanForEnface() && plan.isIdenticalDataLayout(dataLen, batchSize)) {
			return &plan;
		}
	}
	return nullptr;
}


OclTaskPlan * sig_chain::OclContext::getTaskPlanForMeasure(int dataLen, int batchSize)
{
	for (OclTaskPlan& plan : d_ptr->taskPlans) {
		if (plan.isTaskPlanForMeasure() && plan.isIdenticalDataLayout(dataLen, batchSize)) {
			return &plan;
		}
	}
	return nullptr;
}


OclTaskPlan* sig_chain::OclContext::requestTaskPlan(int dataLen, int batchSize, bool unique)
{
	int index = -1;

	if (!unique) {
		// Allow use of pre-existing task plan with same capacity.
		for (int i = 0; i < d_ptr->taskPlans.size(); i++) {
			auto item = &d_ptr->taskPlans[i];
			if (item->isIdenticalDataLayout(dataLen, batchSize)) {
				index = i;
				break;
			}
		}
	}
	else {
		index = insertTaskPlan(dataLen, batchSize);
	}

	d_ptr->currTaskPlan = &d_ptr->taskPlans[index];
	return getCurrentTaskPlan();
}


int sig_chain::OclContext::insertTaskPlan(int dataLen, int batchSize)
{
	OclTaskPlan task;

	d_ptr->taskPlans.push_back(std::move(task));
	int index = (int)(d_ptr->taskPlans.size() - 1);
	return index;
}


void sig_chain::OclContext::releaseTaskPlans(void)
{
	for (OclTaskPlan& plan : d_ptr->taskPlans) {
		plan.releaseTaskPlan();
	}

	d_ptr->taskPlans.clear();
	return;
}


OclTaskPlan * sig_chain::OclContext::getCurrentTaskPlan(void)
{
	/*
	int index = d_ptr->indexOfCurrentTaskPlan;
	if (index < 0 || index >= d_ptr->taskPlans.size()) {
	return nullptr;
	}

	return &d_ptr->taskPlans[index];
	*/
	return d_ptr->currTaskPlan;
}


void sig_chain::OclContext::setCurrentTaskPlan(OclTaskPlan * plan)
{
	d_ptr->currTaskPlan = plan;
	return;
}


bool sig_chain::OclContext::realizeTaskPlan(OclTaskPlan * plan)
{
	if (!isInitiated()) {
		return false;
	}

	bool ret = plan->realizeTaskPlan(getImpl().clContext, getImpl().clQueue);

	return ret;
}


bool sig_chain::OclContext::prepareResamplingParameters(void)
{
#ifndef _NCLFFT
	try
	{
		Resampler* resampler = ChainSetup::getResampler();

		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleSplineBuffers[0], CL_TRUE, 0,
			getImpl().resampleSplineBufferSize,
			resampler->getCubicSplineA(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleSplineBuffers[1], CL_TRUE, 0,
			getImpl().resampleSplineBufferSize,
			resampler->getCubicSplineB(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleSplineBuffers[2], CL_TRUE, 0,
			getImpl().resampleSplineBufferSize,
			resampler->getCubicSplineC(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleSplineBuffers[3], CL_TRUE, 0,
			getImpl().resampleSplineBufferSize,
			resampler->getCubicSplineD(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");

		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleIndexBuffers[0], CL_TRUE, 0,
			getImpl().resampleIndexBufferSize,
			resampler->getLowerPixelIndex(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");

		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleKValueBuffers[0], CL_TRUE, 0,
			getImpl().resampleKValueBufferSize,
			resampler->getkValueBetweenUpperAndLower(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleKValueBuffers[1], CL_TRUE, 0,
			getImpl().resampleKValueBufferSize,
			resampler->getkValueBetweenLowerAndPrevLower(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleKValueBuffers[2], CL_TRUE, 0,
			getImpl().resampleKValueBufferSize,
			resampler->getkValueBetweenNextUpperAndUpper(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().resampleKValueBuffers[3], CL_TRUE, 0,
			getImpl().resampleKValueBufferSize,
			resampler->getkValueLinearized(), 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");

	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::prepareSubtractionParameters(void)
{
#ifndef _NCLFFT
	try {
		unsigned short* spectrum = ChainSetup::getBackgroundSpectrum();

		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			getImpl().subtractBuffers[0], CL_TRUE, 0,
			getImpl().subtractBufferSize, spectrum, 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::preparePhaseShiftParameters(OclTaskPlan* plan)
{
#ifndef _NCLFFT
	try {
		float* shifts = ChainSetup::prepareDispersionCorrection();
		size_t bufferSize = sizeof(float) * LINE_CAMERA_CCD_PIXELS;

		// The amount of Phase shift values along wave numbers linearized around wavelength 
		// center should be prepared at scan operation initialization. 
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			*plan->phaseShiftBuffers(0), CL_TRUE, 0,
			bufferSize, shifts, 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performSpectrumDataCallback(OclTaskPlan* plan, const std::uint16_t * input)
{
	if (plan->useSpectrumDataCallback())
	{
		int width = (int)plan->inputLineSize();
		int height = (int)plan->inputLinesNum();

		if (auto* p = CallbackRegistry::getInstance(); p) {
			p->runOctSpectrumDataCaptured(const_cast<unsigned short*>(input), width, height);
		}
	}
	return true;
}


bool sig_chain::OclContext::performBackgroundSubtraction(OclTaskPlan * plan, const std::uint16_t * input)
{
#ifndef _NCLFFT
	try
	{
		// Copy input host data into device buffer.
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
			*plan->inputBuffers(0), CL_TRUE, 0,
			plan->inputBufferSize(), &input[0], 0, NULL, NULL),
			"clEnqueueWriteBuffer failed");

		if (getImpl().isDebugMode) {
			LogD() << "Input lines data copied: " << StopWatch::getElapsedMillis() << " ms";
		}

		unsigned int numRows = (unsigned int)plan->inputLinesNum();
		unsigned int numCols = (unsigned int)plan->inputLineSize();

		// The pre-filters of a full range frame, see performMovingBackground() and
		// performAxialFlattening(), can not work in place. They pass the spectra on through
		// the second and third output buffers, which are free until the depth FFT, and the
		// last of them leaves the result in the first one for the resampling. The flattening
		// also takes over the windowing, which has to follow it.
		const bool moving = getImpl().movingBackground;
		const bool flatten = getImpl().flattenSpectra;
		const bool windowing = (ChainSetup::useFFTWindowing() && !flatten);
		cl_mem* target = ((moving || flatten) ? plan->outputBuffers(1) : plan->outputBuffers(0));

		if (plan->useBackgroundSubtraction())
		{
			if (windowing) {
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel3, 0, sizeof(cl_mem), plan->inputBuffers(0)), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel3, 1, sizeof(cl_mem), &getImpl().subtractBuffers[0]), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel3, 2, sizeof(cl_mem), target), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel3, 3, sizeof(cl_uint), &numRows), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel3, 4, sizeof(cl_uint), &numCols), "clKernel failed");

				const size_t globalWorkSize[2] = { numCols, numRows };
				::clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clSubtractKernel3, 2,
					NULL, globalWorkSize, NULL, 0, NULL, NULL);
				OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed!");
			}
			else {
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel, 0, sizeof(cl_mem), plan->inputBuffers(0)), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel, 1, sizeof(cl_mem), &getImpl().subtractBuffers[0]), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel, 2, sizeof(cl_mem), target), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel, 3, sizeof(cl_uint), &numRows), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel, 4, sizeof(cl_uint), &numCols), "clKernel failed");

				const size_t globalWorkSize[2] = { numCols, numRows };
				::clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clSubtractKernel, 2,
					NULL, globalWorkSize, NULL, 0, NULL, NULL);
				OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed!");
			}
		}
		else
		{
			if (windowing) {
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel4, 0, sizeof(cl_mem), plan->inputBuffers(0)), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel4, 1, sizeof(cl_mem), target), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel4, 2, sizeof(cl_uint), &numRows), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel4, 3, sizeof(cl_uint), &numCols), "clKernel failed");

				const size_t globalWorkSize[2] = { numCols, numRows };
				::clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clSubtractKernel4, 2,
					NULL, globalWorkSize, NULL, 0, NULL, NULL);
				OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed!");
			}
			else {
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel2, 0, sizeof(cl_mem), plan->inputBuffers(0)), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel2, 1, sizeof(cl_mem), target), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel2, 2, sizeof(cl_uint), &numRows), "clKernel failed");
				OPENCL_V_THROW(::clSetKernelArg(getImpl().clSubtractKernel2, 3, sizeof(cl_uint), &numCols), "clKernel failed");

				const size_t globalWorkSize[2] = { numCols, numRows };
				::clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clSubtractKernel2, 2,
					NULL, globalWorkSize, NULL, 0, NULL, NULL);
				OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed!");
			}
		}

		if (getImpl().isDebugMode) {
			LogD() << "Background subtracted: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performMovingBackground(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		if (getImpl().movingBackground == false) {
			return true;
		}

		unsigned int numRows = (unsigned int)plan->inputLinesNum();
		unsigned int numCols = (unsigned int)plan->inputLineSize();
		unsigned int halfWindow = getImpl().movingHalfWindow;

		// From the buffer the background subtraction left the spectra in, to the one the
		// flattening reads, or straight to the one the resampling reads.
		cl_mem* target = (getImpl().flattenSpectra ? plan->outputBuffers(2) : plan->outputBuffers(0));

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMovingKernel, 0, sizeof(cl_mem), plan->outputBuffers(1)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMovingKernel, 1, sizeof(cl_mem), target), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMovingKernel, 2, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMovingKernel, 3, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMovingKernel, 4, sizeof(cl_uint), &halfWindow), "clKernel failed");

		// One work item per spectrum sample, which runs across the A-lines.
		const size_t globalWorkSize[1] = { numCols };
		OPENCL_V_THROW(clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clFullRangeMovingKernel, 1,
			NULL, globalWorkSize, NULL, 0, NULL, NULL),
			"Full range moving background failed");
		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		if (getImpl().isDebugMode) {
			LogD() << "Full range moving background subtracted: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performAxialFlattening(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		if (getImpl().flattenSpectra == false) {
			return true;
		}

		unsigned int numRows = (unsigned int)plan->inputLinesNum();
		unsigned int numCols = (unsigned int)plan->inputLineSize();
		unsigned int halfWindow = getImpl().flattenHalfWindow;
		unsigned int windowing = (ChainSetup::useFFTWindowing() ? 1 : 0);

		// From the buffer the step before left the spectra in, which is the moving background
		// when it is on and the background subtraction otherwise, to the one the resampling
		// reads.
		cl_mem* source = (getImpl().movingBackground ? plan->outputBuffers(2) : plan->outputBuffers(1));

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeFlattenKernel, 0, sizeof(cl_mem), source), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeFlattenKernel, 1, sizeof(cl_mem), plan->outputBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeFlattenKernel, 2, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeFlattenKernel, 3, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeFlattenKernel, 4, sizeof(cl_uint), &halfWindow), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeFlattenKernel, 5, sizeof(cl_uint), &windowing), "clKernel failed");

		// One work item per A-line, which runs along its spectrum.
		const size_t globalWorkSize[1] = { numRows };
		OPENCL_V_THROW(clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clFullRangeFlattenKernel, 1,
			NULL, globalWorkSize, NULL, 0, NULL, NULL),
			"Full range axial flattening failed");
		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		if (getImpl().isDebugMode) {
			LogD() << "Full range spectra flattened: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performResamplingInput(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		/*
		// Copy input host data into device buffer.
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
		getImpl().clInputMemBuffers[0], CL_TRUE, 0,
		getImpl().inputBufferSizeInBytes, &input[0], 0, NULL, NULL),
		"clEnqueueWriteBuffer failed");

		if (DEBUG_OUT) {
		DebugOut2() << "Line input data copied: " << StopWatch::getElapsedMillis() << " ms";
		}
		*/

		unsigned int numRows = (unsigned int)plan->inputLinesNum();
		unsigned int numCols = (unsigned int)plan->inputLineSize();

		if (plan->useKLinearResampling()) {
			float kInterval = ChainSetup().getResampler()->getLinearizedKValueInterval();

			// The argument data pointed by arg_value is copied and the arg_value pointer can 
			// therefore be resused by the application after clSetKernelArg returns.
			// The argument values specified is the value used by all API calls that enqueue 
			// kernel until the argument values is changed by a call to clSetKernelArg for kernel.
			// https://www.khronos.org/registry/cl/sdk/1.1/docs/man/xhtml/clSetKernelArg.html
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 0, sizeof(cl_mem), plan->outputBuffers(0)), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 1, sizeof(cl_mem), plan->resampleBuffers(0)), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 2, sizeof(cl_uint), &numRows), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 3, sizeof(cl_uint), &numCols), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 4, sizeof(cl_mem), &getImpl().resampleSplineBuffers[0]), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 5, sizeof(cl_mem), &getImpl().resampleSplineBuffers[1]), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 6, sizeof(cl_mem), &getImpl().resampleSplineBuffers[2]), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 7, sizeof(cl_mem), &getImpl().resampleSplineBuffers[3]), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 8, sizeof(cl_mem), &getImpl().resampleIndexBuffers[0]), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 9, sizeof(cl_mem), &getImpl().resampleKValueBuffers[0]), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 10, sizeof(cl_mem), &getImpl().resampleKValueBuffers[1]), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 11, sizeof(cl_mem), &getImpl().resampleKValueBuffers[2]), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clResampleKernel, 12, sizeof(cl_float), &kInterval), "clKernel failed");

			const size_t globalWorkSize[2] = { numCols, numRows };
			::clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clResampleKernel, 2,
				NULL, globalWorkSize, NULL, 0, NULL, NULL);
			OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed!");

			if (getImpl().isDebugMode) {
				LogD() << "Resampling input data: " << StopWatch::getElapsedMillis() << " ms";
			}
		}
		else {
			size_t srcOrgin[3] = { 0 };
			size_t dstOrgin[3] = { 0 };
			size_t region[3] = { 0 };

			region[0] = numCols * sizeof(float);
			region[1] = numRows;
			region[2] = 1;

			size_t srcRowPitch = numCols * sizeof(float);
			size_t srcSlicePitch = 0;
			size_t dstRowPitch = numCols * sizeof(float);
			size_t dstSlicePitch = 0;

			::clEnqueueCopyBufferRect(getImpl().clQueue,
				*plan->outputBuffers(0),
				*plan->resampleBuffers(0),
				srcOrgin, dstOrgin, region,
				srcRowPitch, srcSlicePitch,
				dstRowPitch, dstSlicePitch,
				0, NULL, NULL);
		}

		if (plan->useResampleDataCallback())
		{
			float* output = ChainSetup::getResampleFrameData(plan->resampleBufferSize() / sizeof(float));
			uint32_t width = numCols;
			uint32_t height = numRows;

			OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
				*plan->resampleBuffers(0), CL_TRUE, 0, plan->resampleBufferSize(),
				&output[0], 0, NULL, NULL),
				"Reading the result buffer failed");

			if (auto* p = CallbackRegistry::getInstance(); p) {
				p->runOctResampledDataCaptured(output, width, height);
			}
		}
	}
	catch (std::exception) {
		return false;
	}

#endif
	return true;
}


bool sig_chain::OclContext::performPhaseShiftTransform(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		if (plan->useDispersionCompensation() == false) {
			return true;
		}

		// StopWatch::start();
		// LogD() << "Phase shift transform";

		// Execute fft forward transform.
		cl_mem inputBuffers[2] = { *plan->resampleBuffers(0), *plan->phaseInputBuffers(0) };
		cl_mem outputBuffers[2] = { *plan->phaseOutputBuffers(0), *plan->phaseOutputBuffers(1) };

		OPENCL_V_THROW(clfftEnqueueTransform(
			plan->clfftPlanFwd(),
			CLFFT_FORWARD, 1,
			&getImpl().clQueue, 0, NULL, NULL,
			inputBuffers, outputBuffers, NULL), //clMedBuffer),
			"clfftEnqueueTransform failed");

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		if (getImpl().isDebugMode) {
			LogD() << "Phase shift input data: " << StopWatch::getElapsedMillis() << " ms";
		}

		OPENCL_V_THROW(clfftEnqueueTransform(
			plan->clfftPlanBwd(),
			CLFFT_BACKWARD, 1,
			&getImpl().clQueue, 0, NULL, NULL,
			outputBuffers, outputBuffers, NULL), //clMedBuffer),
			"clfftEnqueueTransform failed");

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		// LogD() << "Phase shift input data: " << StopWatch::getElapsedMillis() << " ms";
		/*
		SigProc::PhaseCorrector* phaseCorr = ChainSetup::getPhaseCorrector();
		float* shifts = phaseCorr->getPhaseShiftValues();

		int bufferLen = getImpl().inputLineSize * getImpl().inputLinesNum;
		float* bufferRe = new float[bufferLen];
		float* bufferIm = new float[bufferLen];

		size_t byteOffset = 0;
		size_t byteCount = bufferLen * sizeof(float);
		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
		getImpl().clPhaseOutputMemBuffers[0], CL_TRUE, byteOffset, byteCount,
		&bufferRe[0], 0, NULL, NULL),
		"Reading the result buffer failed");
		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
		getImpl().clPhaseOutputMemBuffers[1], CL_TRUE, byteOffset, byteCount,
		&bufferIm[0], 0, NULL, NULL),
		"Reading the result buffer failed");

		int index;
		double phase, magnt, shift;
		for (int r = 0; r < getImpl().inputLinesNum; r++) {
		for (int c = 0; c < getImpl().inputLineSize; c++) {
		index = r * getImpl().inputLineSize + c;
		phase = atan2((double)bufferIm[index], (double)bufferRe[index]);
		magnt = hypot((double)bufferIm[index], (double)bufferRe[index]);
		shift = phase - shifts[c];

		bufferRe[index] = (float)(magnt * cos(shift));
		bufferIm[index] = (float)(magnt * sin(shift));
		}
		}

		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
		getImpl().clPhaseOutputMemBuffers[0], CL_TRUE, 0,
		byteCount, &bufferRe[0], 0, NULL, NULL),
		"clEnqueueWriteBuffer failed");
		OPENCL_V_THROW(clEnqueueWriteBuffer(getImpl().clQueue,
		getImpl().clPhaseOutputMemBuffers[1], CL_TRUE, 0,
		byteCount, &bufferIm[0], 0, NULL, NULL),
		"clEnqueueWriteBuffer failed");

		delete[] bufferRe;
		delete[] bufferIm;
		*/

		/*
		size_t byteOffset = sizeof(float) * 2048*128;
		size_t byteCount = sizeof(float) * 2048; // getImpl().outputLinesNum * getImpl().outputLineSizePadded * sizeof(float);
		float outputRe[2048];
		float outputIm[2048];

		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
		getImpl().clPhaseOutputMemBuffers[0], CL_TRUE, byteOffset, byteCount, //getImpl().outputBufferSizeInBytes,
		&outputRe[0], 0, NULL, NULL),
		"Reading the result buffer failed");

		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
		getImpl().clPhaseOutputMemBuffers[1], CL_TRUE, byteOffset, byteCount, //getImpl().outputBufferSizeInBytes,
		&outputIm[0], 0, NULL, NULL),
		"Reading the result buffer failed");
		*/

		if (getImpl().isDebugMode) {
			LogD() << "Phase shift transformed: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performComplexSpectrumTransform(OclTaskPlan * plan)
{
	if (plan->useFullRangeDomain()) {
		return performFullRangeTransform(plan);
	}
	return performPhaseShiftTransform(plan);
}


bool sig_chain::OclContext::performFullRangeTransform(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		unsigned int numRows = (unsigned int)plan->inputLinesNum();
		unsigned int numCols = (unsigned int)plan->inputLineSize();

		OctFullRangeParam param;
		if (auto* p = OctScanOptions::getInstance(); p) {
			param = p->getFullRangeParam();
		}

		// The lowest lateral frequencies hold what does not follow the phase carrier: the
		// reference spectrum, fixed pattern noise and the autocorrelation terms.
		unsigned int cutBins = (unsigned int)(numRows * param.lateralCutoffPercent / 100.0f);
		cutBins = max(cutBins, (unsigned int)OCT_FULL_RANGE_LATERAL_CUTOFF_BINS_MIN);
		unsigned int flip = (param.flipSideband != 0 ? 1 : 0);
		unsigned int dispersion = (plan->useDispersionCompensation() ? 1 : 0);

		// Forward FFT across the A-lines, for every spectrum sample of the resampled B-scan.
		cl_mem inputBuffers[2] = { *plan->resampleBuffers(0), *plan->phaseInputBuffers(0) };
		cl_mem outputBuffers[2] = { *plan->phaseOutputBuffers(0), *plan->phaseOutputBuffers(1) };

		OPENCL_V_THROW(clfftEnqueueTransform(
			plan->clfftPlanLateralFwd(),
			CLFFT_FORWARD, 1,
			&getImpl().clQueue, 0, NULL, NULL,
			inputBuffers, outputBuffers, NULL),
			"clfftEnqueueTransform failed");

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		// Keep one lateral band. The image and its mirror twin carry opposite carrier signs,
		// so they sit on opposite halves of the lateral spectrum.
		const size_t globalWorkSize[2] = { numCols, numRows };

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMaskKernel, 0, sizeof(cl_mem), plan->phaseOutputBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMaskKernel, 1, sizeof(cl_mem), plan->phaseOutputBuffers(1)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMaskKernel, 2, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMaskKernel, 3, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMaskKernel, 4, sizeof(cl_uint), &cutBins), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangeMaskKernel, 5, sizeof(cl_uint), &flip), "clKernel failed");

		OPENCL_V_THROW(clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clFullRangeMaskKernel, 2,
			NULL, globalWorkSize, NULL, 0, NULL, NULL),
			"Full range sideband mask failed");
		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		// Back to the A-line domain, now as complex spectra.
		OPENCL_V_THROW(clfftEnqueueTransform(
			plan->clfftPlanLateralBwd(),
			CLFFT_BACKWARD, 1,
			&getImpl().clQueue, 0, NULL, NULL,
			outputBuffers, outputBuffers, NULL),
			"clfftEnqueueTransform failed");

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		// Dispersion correction and the half-length shift of the depth FFT.
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangePhaseKernel, 0, sizeof(cl_mem), plan->phaseOutputBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangePhaseKernel, 1, sizeof(cl_mem), plan->phaseOutputBuffers(1)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangePhaseKernel, 2, sizeof(cl_mem), plan->phaseShiftBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangePhaseKernel, 3, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangePhaseKernel, 4, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clFullRangePhaseKernel, 5, sizeof(cl_uint), &dispersion), "clKernel failed");

		OPENCL_V_THROW(clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clFullRangePhaseKernel, 2,
			NULL, globalWorkSize, NULL, 0, NULL, NULL),
			"Full range phase shift failed");
		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		if (getImpl().isDebugMode) {
			LogD() << "Full range transformed: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performZeroPaddingInput(OclTaskPlan * plan)
{
	try {
		if (plan->useZeroPadding() == false) {
			return true;
		}

		unsigned int numRows = (unsigned int)plan->inputLinesNum();
		unsigned int numCols = (unsigned int)plan->inputLineSize();

		size_t srcOrgin[3] = { 0 };
		size_t dstOrgin[3] = { 0 };
		size_t region[3] = { 0 };

		region[0] = numCols * sizeof(float);
		region[1] = numRows;
		region[2] = 1;

		unsigned int numColsZero = (unsigned int)plan->inputZeroLineSize();

		size_t srcRowPitch = numCols * sizeof(float);
		size_t srcSlicePitch = 0;// src_row_pitch * getImpl().inputLinesNum;
		size_t dstRowPitch = numColsZero * sizeof(float);
		size_t dstSlicePitch = 0;// dst_row_pitch * getImpl().inputZeroLinesNum;

		if (plan->useDispersionCompensation())
		{
			::clEnqueueCopyBufferRect(getImpl().clQueue,
				*plan->phaseOutputBuffers(0),
				*plan->inputZeroBuffers(0),
				srcOrgin, dstOrgin, region,
				srcRowPitch, srcSlicePitch,
				dstRowPitch, dstSlicePitch,
				0, NULL, NULL);

			::clEnqueueCopyBufferRect(getImpl().clQueue,
				*plan->phaseOutputBuffers(1),
				*plan->inputZeroBuffers(1),
				srcOrgin, dstOrgin, region,
				srcRowPitch, srcSlicePitch,
				dstRowPitch, dstSlicePitch,
				0, NULL, NULL);
		}
		else
		{
			::clEnqueueCopyBufferRect(getImpl().clQueue,
				*plan->resampleBuffers(0),
				*plan->inputZeroBuffers(0),
				srcOrgin, dstOrgin, region,
				srcRowPitch, srcSlicePitch,
				dstRowPitch, dstSlicePitch,
				0, NULL, NULL);
		}
#ifndef _NCLFFT
		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");
#endif
		if (getImpl().isDebugMode) {
			LogD() << "Zero padded input copied: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
	return true;
}


bool sig_chain::OclContext::performInverseTransform(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		if (plan->useZeroPadding())
		{
			OPENCL_V_THROW(clfftEnqueueTransform(
				plan->clfftPlanZero(),
				CLFFT_FORWARD, 1,
				&getImpl().clQueue, 0, NULL, NULL,
				plan->inputZeroBuffers(),
				plan->outputZeroBuffers(),
				NULL), //clMedBuffer),
				"clfftEnqueueTransform failed");

			OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		}
		else if (plan->useDispersionCompensation() || plan->useFullRangeDomain())
		{
			// Complex spectra in the phase output buffers: the analytic signal of each A-line,
			// or the lateral sideband of the B-scan on a full range plan.
			// StopWatch::start();
			// LogD() << "FFT transform";

			OPENCL_V_THROW(clfftEnqueueTransform(
				plan->clfftPlanC2C(),
				CLFFT_FORWARD, 1,
				&getImpl().clQueue, 0, NULL, NULL,
				plan->phaseOutputBuffers(),
				plan->outputBuffers(),
				NULL), //clMedBuffer),
				"clfftEnqueueTransform failed");

			OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

			// LogD() << "FFT transformed: " << StopWatch::getElapsedMillis() << " ms";
		}
		else
		{
			// Execute fft forward transform.'
			/*
			cl_mem *inputBuffers = &getImpl().clResampleOutputMemBuffer[0];
			cl_mem *outputBuffers = &getImpl().clOutputMemBuffers[0];

			size_t byteOffset = 0; // 512 * getImpl().outputLineSizePadded * sizeof(float);
			size_t byteCount = 2048 * 64 * sizeof(float);// getImpl().outputLinesNum * getImpl().outputLineSizePadded * sizeof(float);
			float* output = ChainSetup::getMagnitudeFrameData();

			OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
			inputBuffers[0], CL_TRUE, byteOffset, byteCount, //getImpl().outputBufferSizeInBytes,
			&output[0], 0, NULL, NULL),
			"Reading the result buffer failed");

			CString data, text;
			text.Empty();
			for (int j = 0; j < 2048; j++) {
			data.Format(_T("%04d "), j);
			text += data;
			}
			text += _T("\n");
			DebugOut2() << wtoa(text);

			for (int i = 0; i < 64; i++) {
			text.Empty();
			for (int j = 0; j < 2048; j++) {
			data.Format(_T("%04.0f "), output[i * 2048 + j]);
			text += data;
			}
			text += _T("\n");
			DebugOut2() << wtoa(text);
			}
			text = _T("\n\n\n");
			DebugOut2() << wtoa(text);
			*/

			OPENCL_V_THROW(clfftEnqueueTransform(
				plan->clfftPlan(),
				CLFFT_FORWARD, 1,
				&getImpl().clQueue, 0, NULL, NULL,
				plan->resampleBuffers(),
				plan->outputBuffers(),
				NULL), //clMedBuffer),
				"clfftEnqueueTransform failed");

			OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

			/*
			byteCount = 1025 * 64 * sizeof(float);
			OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
			outputBuffers[0], CL_TRUE, byteOffset, byteCount, //getImpl().outputBufferSizeInBytes,
			&output[0], 0, NULL, NULL),
			"Reading the result buffer failed");

			text.Empty();
			for (int j = 0; j < 2048; j++) {
			data.Format(_T("%04d "), j);
			text += data;
			}
			text += _T("\n");
			DebugOut2() << wtoa(text);

			for (int i = 0; i < 64; i++) {
			text.Empty();
			for (int j = 0; j < 1025; j++) {
			data.Format(_T("%04.0f "), output[i * 1025 + j]);
			text += data;
			}
			text += _T("\n");
			DebugOut2() << wtoa(text);
			}
			text = _T("\n\n\n");
			DebugOut2() << wtoa(text);
			*/
		}

		if (getImpl().isDebugMode) {
			LogD() << "FFT transformed: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performZeroPaddingOutput(OclTaskPlan * plan)
{
	try {
		if (plan->useZeroPadding() == false) {
			return true;
		}

		unsigned int numRows = (unsigned int)plan->outputLinesNum();
		unsigned int numCols = (unsigned int)plan->outputLineSize();

		size_t srcOrgin[3] = { 0 };
		size_t dstOrgin[3] = { 0 };
		size_t region[3] = { 0 };

		region[0] = numCols * sizeof(float);
		region[1] = numRows;
		region[2] = 1;

		unsigned int numColsZero = (unsigned int)plan->outputZeroLineSize();
		unsigned int numColsPadd = (unsigned int)plan->outputLineSizePadded();

		// Copy initial part of zero padded result into output buffer.
		size_t srcRowPitch = numColsZero * sizeof(float);
		size_t srcSlicePitch = 0;// src_row_pitch * getImpl().outputZeroLinesNum;
		size_t dstRowPitch = numColsPadd * sizeof(float);
		size_t dstSlicePitch = 0;// dst_row_pitch * getImpl().outputLinesNum;

		::clEnqueueCopyBufferRect(getImpl().clQueue,
			*plan->outputZeroBuffers(0),
			*plan->outputBuffers(0),
			srcOrgin, dstOrgin, region,
			srcRowPitch, srcSlicePitch,
			dstRowPitch, dstSlicePitch,
			0, NULL, NULL);

		::clEnqueueCopyBufferRect(getImpl().clQueue,
			*plan->outputZeroBuffers(1),
			*plan->outputBuffers(1),
			srcOrgin, dstOrgin, region,
			srcRowPitch, srcSlicePitch,
			dstRowPitch, dstSlicePitch,
			0, NULL, NULL);

#ifndef _NCLFFT
		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");
#endif

		if (getImpl().isDebugMode) {
			LogD() << "Zero padded output copied: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
	return true;
}


bool sig_chain::OclContext::performFixedNoiseReduction(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		if (plan->useFixedNoiseReduction() == false) {
			return true;
		}

		// StopWatch::start();
		// LogD() << "Fixed noise reduction";

		unsigned int numRows = (unsigned int)plan->depthLinesNum();
		unsigned int numCols = (unsigned int)plan->outputLineSize();
		unsigned int lineSize = (unsigned int)plan->outputLineSizePadded();
		unsigned int rowOffset = (unsigned int)plan->imageRowOffset();

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionRealKernel, 0, sizeof(cl_mem), plan->outputBuffers()), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionRealKernel, 1, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionRealKernel, 2, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionRealKernel, 3, sizeof(cl_uint), &rowOffset), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionRealKernel, 4, sizeof(cl_uint), &lineSize), "clKernel failed");

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionImagKernel, 0, sizeof(cl_mem), plan->outputBuffers(1)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionImagKernel, 1, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionImagKernel, 2, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionImagKernel, 3, sizeof(cl_uint), &rowOffset), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clReductionImagKernel, 4, sizeof(cl_uint), &lineSize), "clKernel failed");


		size_t height = plan->grayScaleImageHeight();
		const size_t globalWorkSize[1] = { height };

		::clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clReductionRealKernel, 1,
			NULL, globalWorkSize, NULL, 0, NULL, NULL);

		::clEnqueueNDRangeKernel(getImpl().clQueue, getImpl().clReductionImagKernel, 1,
			NULL, globalWorkSize, NULL, 0, NULL, NULL);

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		if (getImpl().isDebugMode) {
			LogD() << "Fixed noise reduction: " << StopWatch::getElapsedMillis() << " ms";
		}

		// LogD() << "Fixed noise reduction: " << StopWatch::getElapsedMillis() << " ms";
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performMagnitudeOfComplex(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		unsigned int numRows = (unsigned int)plan->grayScaleImageHeight();
		unsigned int numCols = (unsigned int)plan->grayScaleImageWidth();
		unsigned int lineSize = (unsigned int)plan->outputLineSizePadded();
		unsigned int rowOffset = (unsigned int)plan->imageRowOffset();

		if (plan->useIntensityDataCallback())
		{
			rowOffset = 0;
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel2, 0, sizeof(cl_mem), plan->outputBuffers(0)), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel2, 1, sizeof(cl_mem), plan->outputBuffers(1)), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel2, 2, sizeof(cl_mem), plan->outputBuffers(2)), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel2, 3, sizeof(cl_uint), &numRows), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel2, 4, sizeof(cl_uint), &numCols), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel2, 5, sizeof(cl_uint), &rowOffset), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel2, 6, sizeof(cl_uint), &lineSize), "clKernel failed");

			unsigned int numRows2 = (unsigned int)plan->depthLinesNum();
			unsigned int numCols2 = (unsigned int)plan->outputLineSize();

			const size_t globalWorkSize[2] = { numCols2, numRows2 };
			::clEnqueueNDRangeKernel(getImpl().clQueue,
				getImpl().clMagnitudeKernel2, 2,
				NULL, globalWorkSize, NULL, 0, NULL, NULL);

			OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");
			
			if (getImpl().isDebugMode) {
				LogD() << "Complex magnitude: " << StopWatch::getElapsedMillis() << " ms";
			}

			// int byteOffset = FFT_IMAGE_ROW_OFFSET * getImpl().outputLineSizePadded * sizeof(float);
			// int byteReads = FFT_IMAGE_ROW_SIZE * getImpl().outputLineSizePadded * sizeof(float);
			size_t byteOffset = 0; // 512 * getImpl().outputLineSizePadded * sizeof(float);
			size_t byteCount = (size_t)numRows2 * lineSize * sizeof(float);

			float* output = ChainSetup::getMagnitudeFrameData((size_t)numRows2 * lineSize);
			uint32_t width = (uint32_t)numCols2; // getImpl().outputLineSizePadded;
			uint32_t height = (uint32_t)numRows2;

			OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
				*plan->outputBuffers(2),
				CL_TRUE, byteOffset, byteCount, //getImpl().outputBufferSizeInBytes,
				&output[0], 0, NULL, NULL),
				"Reading the result buffer failed");

			if (auto* p = CallbackRegistry::getInstance(); p) {
				p->runOctIntensityDataCaptured(output, width, height);
			}
		}
		else
		{
			// StopWatch::start();
			// LogD() << "Complex magnitude";

			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel, 0, sizeof(cl_mem), plan->outputBuffers(0)), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel, 1, sizeof(cl_mem), plan->outputBuffers(1)), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel, 2, sizeof(cl_mem), plan->outputBuffers(2)), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel, 3, sizeof(cl_uint), &numRows), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel, 4, sizeof(cl_uint), &numCols), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel, 5, sizeof(cl_uint), &rowOffset), "clKernel failed");
			OPENCL_V_THROW(::clSetKernelArg(getImpl().clMagnitudeKernel, 6, sizeof(cl_uint), &lineSize), "clKernel failed");

			const size_t globalWorkSize[2] = { numCols, numRows };
			::clEnqueueNDRangeKernel(getImpl().clQueue,
				getImpl().clMagnitudeKernel, 2,
				NULL, globalWorkSize, NULL, 0, NULL, NULL);

			OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

			if (getImpl().isDebugMode) {
				LogD() << "Complex magnitude: " << StopWatch::getElapsedMillis() << " ms";
			}

			if (plan->isTaskPlanForMeasure()) {
				if (AngioSetup::isSavingBuffersToFiles() && ChainSetup::isAngioPattern())
				{
					unsigned int numRows2 = (unsigned int)plan->outputLinesNum();
					unsigned int numCols2 = (unsigned int)plan->outputLineSize();

					size_t byteOffset = 0;
					size_t byteCount = numRows2 * lineSize * sizeof(float);
					uint32_t width = (uint32_t)numCols2; // getImpl().outputLineSizePadded;
					uint32_t height = (uint32_t)numRows2;
					uint32_t linePadds = (lineSize - width);
				
					AngioSetup::resetImageBuffers(width, height, 0);
					auto buffer = vector<float>(numRows2 * lineSize, 0.0f);

					OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
						*plan->outputBuffers(0),
						CL_TRUE, byteOffset, byteCount, //getImpl().outputBufferSizeInBytes,
						&buffer[0], 0, NULL, NULL),
						"Reading real part of the result buffer failed");

					AngioSetup::copyImageRealsToBuffer(&buffer[0], width, height, linePadds);

					OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
						*plan->outputBuffers(1),
						CL_TRUE, byteOffset, byteCount, //getImpl().outputBufferSizeInBytes,
						&buffer[0], 0, NULL, NULL),
						"Reading real part of the result buffer failed");

					AngioSetup::copyImageImagsToBuffer(&buffer[0], width, height, linePadds);
				}
			}

			// LogD() << "Complex magnitude: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performMagnitudeHistogram(OclTaskPlan * plan)
{
#ifndef _NCLFFT
	try {
		unsigned int numRows = (unsigned int)plan->grayScaleImageHeight(); //getImpl().outputLinesNum;
		unsigned int numCols = (unsigned int)plan->grayScaleImageWidth(); // getImpl().outputLineSize;
		unsigned int rowOffset = (unsigned int)plan->imageRowOffset();
		unsigned int lineSize = (unsigned int)plan->outputLineSizePadded();

		unsigned int columnStep = (numCols / MAGNITUDE_SCAN_LINES_NUM);
		unsigned int blockSize = MAGNITUDE_BLOCK_ITEMS;
		unsigned int histBins = MAGNITUDE_HISTOGRAM_BINS; // 40960; 
		unsigned int divider = MAGNITUDE_VALUE_DIVIDER;  // 10;

		unsigned int bgdSize = (unsigned int)(numRows * GRAY_SCALE_GROUND_SIZE_RATIO);
		unsigned int sigSize = (unsigned int)(numRows * GRAY_SCALE_SIGNAL_SIZE_RATIO);

		sigSize = (sigSize <= 0 ? 1 : sigSize);

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 0, sizeof(cl_mem), plan->outputBuffers(2)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 1, sizeof(cl_mem), plan->histogramBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 2, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 3, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 4, sizeof(cl_uint), &rowOffset), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 5, sizeof(cl_uint), &lineSize), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 6, sizeof(cl_uint), &columnStep), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 7, sizeof(cl_uint), &blockSize), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 8, sizeof(cl_uint), &histBins), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 9, sizeof(cl_uint), &divider), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 10, sizeof(cl_uint), &sigSize), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clHistogramKernel, 11, sizeof(cl_uint), &bgdSize), "clKernel failed");

		unsigned int numScanLines = MAGNITUDE_SCAN_LINES_NUM;
		unsigned int blocks[MAGNITUDE_BLOCK_BUFFER_SIZE];

		const size_t globalWorkSize[1] = { numScanLines };
		::clEnqueueNDRangeKernel(getImpl().clQueue,
			getImpl().clHistogramKernel, 1,
			NULL, globalWorkSize, NULL, 0, NULL, NULL);

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		if (getImpl().isDebugMode) {
			LogD() << "Magnitude histogram: " << StopWatch::getElapsedMillis() << " ms";
		}

		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
			*plan->histogramBuffers(0),
			CL_TRUE, 0, plan->histogramBufferSize(),
			&blocks, 0, NULL, NULL),
			"Reading the result buffer failed");

		unsigned int lineStart = (ChainSetup::isCorneaScan() ? MAGNITUDE_START_LINES_CORNEA : 0);
		unsigned int lineClose = (ChainSetup::isCorneaScan() ? MAGNITUDE_CLOSE_LINES_CORNEA : (numScanLines - 1));

		unsigned int sum[4] = { 0 };
		unsigned int lineCount = 0;
		unsigned int sigMax = 0;
		for (unsigned int i = lineStart; i <= lineClose; i++) {
			if (blocks[i*MAGNITUDE_BLOCK_ITEMS + 2] >= MAGNITUDE_NOISE_VALUE_MAX) {
				continue;
			}
			/*
			if (i >= MAGNITUDE_START_CENTER_BLOCK && i <= MAGNITUDE_CLOSE_CENTER_BLOCK) {
				continue;
			}
			*/

			sum[0] += blocks[i*MAGNITUDE_BLOCK_ITEMS];
			sum[1] += blocks[i*MAGNITUDE_BLOCK_ITEMS + 1];
			sum[2] += blocks[i*MAGNITUDE_BLOCK_ITEMS + 2];
			sum[3] += blocks[i*MAGNITUDE_BLOCK_ITEMS + 3];
			lineCount++;

			sigMax = max(sigMax, blocks[i*MAGNITUDE_BLOCK_ITEMS + 3]);
			// LogT() << blocks[i*MAGNITUDE_BLOCK_ITEMS] << ", " << blocks[i*MAGNITUDE_BLOCK_ITEMS+1] << ", " << blocks[i*MAGNITUDE_BLOCK_ITEMS+2] << ", " << blocks[i*MAGNITUDE_BLOCK_ITEMS+3];
		}

		unsigned int magnPeakIndexAverage = 0; // (unsigned int)(sum[0] / numScanLines);
		unsigned int magnPeakLevelAverage = 0; // (unsigned int)(sum[1] / numScanLines);


		if (lineCount > 0) {
			unsigned int peakLevel = (unsigned int)(sum[3] / lineCount);
			unsigned int peakPhaseSum = 0;
			unsigned int peakIndexSum = 0;
			unsigned int peakCount = 0;

			for (unsigned int i = lineStart; i <= lineClose; i++) {
				if (blocks[i*MAGNITUDE_BLOCK_ITEMS + 2] >= MAGNITUDE_NOISE_VALUE_MAX) {
					continue;
				}
				if (i >= MAGNITUDE_START_CENTER_BLOCK && i <= MAGNITUDE_CLOSE_CENTER_BLOCK) {
					continue;
				}

				int peakPhase = (blocks[i*MAGNITUDE_BLOCK_ITEMS + 3] - peakLevel);
				if (peakPhase >= 0) {
					peakPhaseSum += (peakPhase + 1);
					peakIndexSum += (blocks[i*MAGNITUDE_BLOCK_ITEMS] * peakPhase);
					peakCount++;
				}
			}

			if (peakCount > 0) {
				magnPeakIndexAverage = peakIndexSum / peakPhaseSum;
				magnPeakLevelAverage = peakPhaseSum / peakCount + peakLevel;
			}
		}

		float bgdAvg = (lineCount <= 0 ? 0.0f : (float)sum[2] / lineCount);
		float sigAvg = (lineCount <= 0 ? 0.0f : (float)sum[3] / lineCount);
		float snrRate, quality;

		// sigAvg = (float)sigMax;

		if (bgdAvg <= 0.0f) {
			snrRate = 0.0f;
			quality = 0.0f;
		}
		else {
			snrRate = (float)(MAGNITUDE_SNR_BASE * log10(sigAvg / bgdAvg));

			float snrMin, snrMax;

			if (ChainSetup::getScanPattern().isSpeedFast()) {
				snrMin = IMAGE_QUALITY_SNR_MIN_FAST;
				snrMax = IMAGE_QUALITY_SNR_MAX_FAST;
			}
			else if (ChainSetup::getScanPattern().isSpeedFaster()) {
				snrMin = IMAGE_QUALITY_SNR_MIN_FASTER;
				snrMax = IMAGE_QUALITY_SNR_MAX_FASTER;
			}
			else if (ChainSetup::getScanPattern().isSpeedNormal()) {
				snrMin = IMAGE_QUALITY_SNR_MIN_NORMAL;
				snrMax = IMAGE_QUALITY_SNR_MAX_NORMAL;
			}
			else {
				snrMin = IMAGE_QUALITY_SNR_MIN_SLOW;
				snrMax = IMAGE_QUALITY_SNR_MAX_SLOW;
			}

			quality = snrRate;
			quality = (quality < snrMin ? snrMin : quality);
			quality = (quality > snrMax ? snrMax : quality);
			quality = ((quality - snrMin) / (snrMax - snrMin)) * IMAGE_QUALITY_INDEX_SIZE;
		}

		float magnSignalNoiseRatio = snrRate;
		float magnSignalLevelLog = log10(sigAvg);
		float magnNoiseLevelLog = log10(bgdAvg);

		float imageQuality = quality;
		unsigned int imageReferPoint = magnPeakIndexAverage;

		plan->logOfImageSignal(true, magnSignalLevelLog);
		plan->logOfImageBackground(true, magnNoiseLevelLog);
		plan->indexOfImageQuality(true, imageQuality);
		plan->ratioOfImageSignal(true, magnSignalNoiseRatio);
		plan->referencePoint(true, imageReferPoint);
		
		// if (DEBUG_OUT) {
		/*
		static unsigned long long count = 0;
		if (++count % 100 == 0 || (plan->isTaskPlanForMeasure() || plan->isTaskPlanForPreview())) {
			LogD() << "Magnitude peak index: " << magnPeakIndexAverage;
			LogD() << "Magnitude peak level: " << magnPeakLevelAverage;
			LogD() << "Signal / Noise ratio: " << magnSignalNoiseRatio;
			LogD() << "Signal level: " << sigAvg << ", log10: " << magnSignalLevelLog;
			LogD() << "Noise level: " << bgdAvg << ", log10: " << magnNoiseLevelLog;
			LogD() << "Image quality: " << imageQuality << ", snrRate: " << snrRate;
			LogD() << "Reference point: " << imageReferPoint;
		}
		*/
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performAdaptiveGrayScale(OclTaskPlan * plan, std::uint8_t * output)
{
#ifndef _NCLFFT
	try {
		unsigned int numRows = (unsigned int)plan->grayScaleImageHeight(); //getImpl().outputLinesNum;
		unsigned int numCols = (unsigned int)plan->grayScaleImageWidth(); // getImpl().outputLineSize;
		unsigned int rowOffset = (unsigned int)plan->imageRowOffset();
		unsigned int lineSize = (unsigned int)plan->outputLineSizePadded();
		unsigned int linesNum = (unsigned int)plan->depthLinesNum();

		float sigLog = plan->logOfImageSignal();
		float bgdLog = plan->logOfImageBackground();

		float rangeMin;

		if (ChainSetup::isCorneaScan()) {
			if (ChainSetup::getScanPattern().isSpeedFast()) {
				rangeMin = GRAY_SCALE_LOG_RANGE_CORNEA_FAST;
			}
			else if (ChainSetup::getScanPattern().isSpeedFaster()) {
				rangeMin = GRAY_SCALE_LOG_RANGE_CORNEA_FASTER;
			}
			else if (ChainSetup::getScanPattern().isSpeedNormal()) {
				rangeMin = GRAY_SCALE_LOG_RANGE_CORNEA_NORMAL;
			}
			else {
				rangeMin = GRAY_SCALE_LOG_RANGE_CORNEA_SLOW;
			}
		}
		else {
			if (ChainSetup::getScanPattern().isSpeedFast()) {
				rangeMin = GRAY_SCALE_LOG_RANGE_RETINA_FAST;
			}
			else if (ChainSetup::getScanPattern().isSpeedFaster()) {
				rangeMin = GRAY_SCALE_LOG_RANGE_RETINA_FASTER;
			}
			else if (ChainSetup::getScanPattern().isSpeedNormal()) {
				rangeMin = GRAY_SCALE_LOG_RANGE_RETINA_NORMAL;
			}
			else {
				rangeMin = GRAY_SCALE_LOG_RANGE_RETINA_SLOW;
			}
		}

		// Scaling parameters should be updated at running time. 
		if (plan->useAdaptiveGrayscale())
		{
			rangeMin = GRAY_SCALE_LOG_RANGE_MIN;
			if ((sigLog - bgdLog) < rangeMin) {
				sigLog = bgdLog + rangeMin;
			}
			else {
				sigLog += 0.125f;
			}
		}
		else {
			sigLog = GRAY_SCALE_LOG_VALUE_MAX;
			bgdLog = GRAY_SCALE_LOG_VALUE_MIN;
		}

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 0, sizeof(cl_mem), plan->outputBuffers(2)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 1, sizeof(cl_mem), plan->grayScaleBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 2, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 3, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 4, sizeof(cl_uint), &rowOffset), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 5, sizeof(cl_uint), &lineSize), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 6, sizeof(cl_uint), &linesNum), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 7, sizeof(cl_float), &sigLog), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clGrayScaleOutputKernel, 8, sizeof(cl_float), &bgdLog), "clKernel failed");


		const size_t globalWorkSize[2] = { numCols, numRows };
		OPENCL_V_THROW(clEnqueueNDRangeKernel(getImpl().clQueue,
			getImpl().clGrayScaleOutputKernel, 2,
			NULL, globalWorkSize, NULL, 0, NULL, NULL),
			"Gray scale output failed");

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");

		if (getImpl().isDebugMode) {
			LogD() << "Gray scale output: " << StopWatch::getElapsedMillis() << " ms";
		}

		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
			*plan->grayScaleBuffers(0),
			CL_TRUE, 0, plan->grayScaleBufferSize(),
			&output[0], 0, NULL, NULL),
			"Reading the result buffer failed");

		/*
		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
		outBuffers[1], CL_TRUE, 0, getImpl().outputBufferSizeInBytes,
		&outputImag[0], 0, NULL, NULL),
		"Reading the result buffer failed");
		*/
		if (getImpl().isDebugMode) {
			LogD() << "Output image copied: " << StopWatch::getElapsedMillis() << " ms";
		}

	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performIntensityAmplitude(OclTaskPlan * plan, float * output)
{
#ifndef _NCLFFT
	try {
		unsigned int numRows = (unsigned int)plan->grayScaleImageHeight(); //getImpl().outputLinesNum;
		unsigned int numCols = (unsigned int)plan->grayScaleImageWidth(); // getImpl().outputLineSize;
		unsigned int rowOffset = (unsigned int)plan->imageRowOffset();
		unsigned int lineSize = (unsigned int)plan->outputLineSizePadded();
		unsigned int linesNum = (unsigned int)plan->depthLinesNum();

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clAmplitudeOutputKernel, 0, sizeof(cl_mem), plan->outputBuffers(2)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clAmplitudeOutputKernel, 1, sizeof(cl_mem), plan->amplitudeBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clAmplitudeOutputKernel, 2, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clAmplitudeOutputKernel, 3, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clAmplitudeOutputKernel, 4, sizeof(cl_uint), &rowOffset), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clAmplitudeOutputKernel, 5, sizeof(cl_uint), &lineSize), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clAmplitudeOutputKernel, 6, sizeof(cl_uint), &linesNum), "clKernel failed");

		const size_t globalWorkSize[2] = { numCols, numRows };
		OPENCL_V_THROW(clEnqueueNDRangeKernel(getImpl().clQueue,
			getImpl().clAmplitudeOutputKernel, 2,
			NULL, globalWorkSize, NULL, 0, NULL, NULL),
			"Amplitude output failed");

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");
		if (getImpl().isDebugMode) {
			LogD() << "Amplitude output: " << StopWatch::getElapsedMillis() << " ms";
		}

		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
			*plan->amplitudeBuffers(0),
			CL_TRUE, 0, plan->amplitudeBufferSize(),
			&output[0], 0, NULL, NULL),
			"Reading the output buffer failed");

		/*
		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
		outBuffers[1], CL_TRUE, 0, getImpl().outputBufferSizeInBytes,
		&outputImag[0], 0, NULL, NULL),
		"Reading the result buffer failed");
		*/
		if (getImpl().isDebugMode) {
			LogD() << "Amplitude image copied: " << StopWatch::getElapsedMillis() << " ms";
		}
	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::performAxialProjection(OclTaskPlan * plan, std::uint8_t* laterals)
{
#ifndef _NCLFFT
	if (/* !plan->isTaskPlanForMeasure() ||*/ laterals == nullptr) {
		return true;
	}

	try {
		unsigned int numRows = (unsigned int)plan->grayScaleImageHeight(); //getImpl().outputLinesNum;
		unsigned int numCols = (unsigned int)plan->grayScaleImageWidth(); // getImpl().outputLineSize;
		unsigned int rowStart = 0;
		unsigned int rowClose = numRows - 1;

		if (plan->isTaskPlanForEnface()/* || plan->isTaskPlanForMeasure() */) {
			if (auto* p = OctScanOptions::getInstance(); p) {
				auto [startY, endY] = p->getEnfacePreviewSlabRange();
				rowStart = min((unsigned int)max(startY, 0), numRows - 1);
				rowClose = min((unsigned int)max(startY, endY), numRows - 1);
			}
		}

		OPENCL_V_THROW(::clSetKernelArg(getImpl().clProjectionKernel, 0, sizeof(cl_mem), plan->grayScaleBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clProjectionKernel, 1, sizeof(cl_mem), plan->projectionBuffers(0)), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clProjectionKernel, 2, sizeof(cl_uint), &numRows), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clProjectionKernel, 3, sizeof(cl_uint), &numCols), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clProjectionKernel, 4, sizeof(cl_uint), &rowStart), "clKernel failed");
		OPENCL_V_THROW(::clSetKernelArg(getImpl().clProjectionKernel, 5, sizeof(cl_uint), &rowClose), "clKernel failed");

		const size_t globalWorkSize[1] = { numCols };
		OPENCL_V_THROW(clEnqueueNDRangeKernel(getImpl().clQueue,
			getImpl().clProjectionKernel, 1,
			NULL, globalWorkSize, NULL, 0, NULL, NULL),
			"Axial projection failed");

		OPENCL_V_THROW(clFinish(getImpl().clQueue), "clFinish failed");
		if (getImpl().isDebugMode) {
			LogD() << "Axial projection output: " << StopWatch::getElapsedMillis() << " ms";
		}

		std::uint8_t* profile = laterals; // plan->lateralProfile();
		OPENCL_V_THROW(clEnqueueReadBuffer(getImpl().clQueue,
			*plan->projectionBuffers(0),
			CL_TRUE, 0, plan->projectionBufferSize(),
			&profile[0], 0, NULL, NULL),
			"Reading the result buffer failed");

		if (getImpl().isDebugMode) {
			LogD() << "Axial projection copied: " << StopWatch::getElapsedMillis() << " ms";
		}

	}
	catch (std::exception) {
		return false;
	}
#endif
	return true;
}

bool sig_chain::OclContext::initializeKernels(void)
{
	if (!createCommandQueue()) {
		return false;
	}
	if (!createBackgroundSubtractionKernel()) {
		return false;
	}
	if (!createResamplingInputKernel()) {
		return false;
	}
	if (!createFixedNoiseReductionKernel()) {
		return false;
	}
	if (!createComplexMagnitudeKernel()) {
		return false;
	}
	if (!createMagnitudeHistogramKernel()) {
		return false;
	}
	if (!createAdaptiveGrayScaleKernel()) {
		return false;
	}
	if (!createIntensityAmplitudeKernel()) {
		return false;
	}
	if (!createAxialProjectionKernel()) {
		return false;
	}
	if (!createFullRangeKernel()) {
		return false;
	}
	return true;
}


void sig_chain::OclContext::releaseKernels(void)
{
	releaseBackgroundSubtractionKernel();
	releaseResamplingInputKernel();
	releaseFixedNoiseReductionKernel();
	releaseComplexMagnitudeKernel();
	releaseMagnitudeHistogramKernel();
	releaseAdaptiveGrayScaleKernel();
	releaseIntensityAmplitudeKernel();
	releaseAxialProjectionKernel();
	releaseFullRangeKernel();
	releaseCommandQueue();
	return;
}


bool sig_chain::OclContext::createCommandQueue(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		// Create command queue and in-out opencl buffers.
		cl_uint command_queue_flags = 0;
		createOpenCLCommandQueue(getImpl().clContext,
			command_queue_flags, getImpl().clQueue,
			getImpl().clDeviceIds, 0, 0, NULL, 0, 0, NULL);
	}
	catch (std::exception) {
		releaseCommandQueue();
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::createBackgroundSubtractionKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clSubtractProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getBackgroundSubtractionSource());

		createOpenCLKernel(getImpl().clSubtractProgram,
			getImpl().clSubtractKernel, "backgroundSubtraction");

		createOpenCLKernel(getImpl().clSubtractProgram,
			getImpl().clSubtractKernel2, "backgroundSubtraction2");

		createOpenCLKernel(getImpl().clSubtractProgram,
			getImpl().clSubtractKernel3, "backgroundSubtraction3");

		createOpenCLKernel(getImpl().clSubtractProgram,
			getImpl().clSubtractKernel4, "backgroundSubtraction4");

		size_t bufferSize = sizeof(unsigned short) * LINE_CAMERA_CCD_PIXELS;
		getImpl().subtractBufferSize = bufferSize;

		createOpenCLMemoryBuffer(
			getImpl().clContext,
			bufferSize,
			1,
			getImpl().subtractBuffers,
			CL_MEM_READ_ONLY);
	}
	catch (std::exception) {
		releaseBackgroundSubtractionKernel();
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::createResamplingInputKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clResampleProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getResamplingInputSource());

		createOpenCLKernel(getImpl().clResampleProgram,
			getImpl().clResampleKernel, "resamplingInput");

		size_t indexSize = sizeof(unsigned short) * LINE_CAMERA_CCD_PIXELS;
		size_t valueSize = sizeof(float) * LINE_CAMERA_CCD_PIXELS;

		getImpl().resampleKValueBufferSize = valueSize;
		getImpl().resampleIndexBufferSize = indexSize;
		getImpl().resampleSplineBufferSize = valueSize;

		createOpenCLMemoryBuffer(
			getImpl().clContext,
			indexSize,
			1,
			getImpl().resampleIndexBuffers,
			CL_MEM_READ_ONLY);

		createOpenCLMemoryBuffer(getImpl().clContext,
			valueSize,
			4,
			getImpl().resampleKValueBuffers,
			CL_MEM_READ_ONLY);

		createOpenCLMemoryBuffer(getImpl().clContext,
			valueSize,
			4,
			getImpl().resampleSplineBuffers,
			CL_MEM_READ_ONLY);
	}
	catch (std::exception) {
		releaseResamplingInputKernel();
		return false;
	}
#endif

	return true;
}


bool sig_chain::OclContext::createFixedNoiseReductionKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clReductionProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getFixedNoiseReductionSource());

		createOpenCLKernel(getImpl().clReductionProgram,
			getImpl().clReductionRealKernel, "fixedNoiseReduction");

		createOpenCLKernel(getImpl().clReductionProgram,
			getImpl().clReductionImagKernel, "fixedNoiseReduction");
	}
	catch (std::exception) {
		releaseFixedNoiseReductionKernel();
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::createComplexMagnitudeKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clMagnitudeProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getComplexMagnitudeSource());

		createOpenCLKernel(getImpl().clMagnitudeProgram,
			getImpl().clMagnitudeKernel, "complexMagnitude");

		createOpenCLKernel(getImpl().clMagnitudeProgram,
			getImpl().clMagnitudeKernel2, "complexMagnitude");
	}
	catch (std::exception) {
		releaseComplexMagnitudeKernel();
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::createMagnitudeHistogramKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clHistogramProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getMagnitudeHistogramSource2());

		createOpenCLKernel(getImpl().clHistogramProgram,
			getImpl().clHistogramKernel, "magnitudeHistogram");
	}
	catch (std::exception) {
		releaseMagnitudeHistogramKernel();
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::createAdaptiveGrayScaleKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clGrayScaleProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getAdaptiveGrayScaleSource2());

		createOpenCLKernel(getImpl().clGrayScaleProgram,
			getImpl().clGrayScaleOutputKernel, "adaptiveGrayScale");
	}
	catch (std::exception) {
		releaseAdaptiveGrayScaleKernel();
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::createIntensityAmplitudeKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clAmplitudeProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getIntensityAmplitudeSource());

		createOpenCLKernel(getImpl().clAmplitudeProgram,
			getImpl().clAmplitudeOutputKernel, "intensityAmplitude");
	}
	catch (std::exception) {
		releaseIntensityAmplitudeKernel();
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::createAxialProjectionKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clProjectionProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getAxialProjectionSource());

		createOpenCLKernel(getImpl().clProjectionProgram,
			getImpl().clProjectionKernel, "axialProjection");
	}
	catch (std::exception) {
		releaseAxialProjectionKernel();
		return false;
	}
#endif
	return true;
}


bool sig_chain::OclContext::createFullRangeKernel(void)
{
#ifndef _NCLFFT
	if (!isInitiated()) {
		return false;
	}

	try {
		createOpenCLProgram(getImpl().clFullRangeProgram,
			getImpl().clContext, getImpl().clDeviceIds[0],
			OclKernel::getFullRangeSource());

		createOpenCLKernel(getImpl().clFullRangeProgram,
			getImpl().clFullRangeMovingKernel, "fullRangeMovingBackground");

		createOpenCLKernel(getImpl().clFullRangeProgram,
			getImpl().clFullRangeFlattenKernel, "fullRangeAxialFlatten");

		createOpenCLKernel(getImpl().clFullRangeProgram,
			getImpl().clFullRangeMaskKernel, "fullRangeSidebandMask");

		createOpenCLKernel(getImpl().clFullRangeProgram,
			getImpl().clFullRangePhaseKernel, "fullRangePhaseShift");
	}
	catch (std::exception) {
		releaseFullRangeKernel();
		return false;
	}
#endif
	return true;
}


void sig_chain::OclContext::releaseCommandQueue(void)
{
#ifndef _NCLFFT
	cleanupCL(&getImpl().clContext, &getImpl().clQueue,
		0, NULL, 0, NULL, NULL);
	return;
#endif
}


void sig_chain::OclContext::releaseBackgroundSubtractionKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLMemBuffer(1, getImpl().subtractBuffers);
	releaseOpenCLKernel(getImpl().clSubtractKernel);
	releaseOpenCLKernel(getImpl().clSubtractKernel2);
	releaseOpenCLKernel(getImpl().clSubtractKernel3);
	releaseOpenCLKernel(getImpl().clSubtractKernel4);
	releaseOpenCLProgram(getImpl().clSubtractProgram);
	return;
#endif
}


void sig_chain::OclContext::releaseResamplingInputKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLMemBuffer(1, getImpl().resampleIndexBuffers);
	releaseOpenCLMemBuffer(4, getImpl().resampleSplineBuffers);
	releaseOpenCLMemBuffer(4, getImpl().resampleKValueBuffers);

	releaseOpenCLKernel(getImpl().clResampleKernel);
	releaseOpenCLProgram(getImpl().clResampleProgram);
	return;
#endif
}


void sig_chain::OclContext::releaseFixedNoiseReductionKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLKernel(getImpl().clReductionRealKernel);
	releaseOpenCLKernel(getImpl().clReductionImagKernel);
	releaseOpenCLProgram(getImpl().clReductionProgram);
	return;
#endif
}


void sig_chain::OclContext::releaseComplexMagnitudeKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLKernel(getImpl().clMagnitudeKernel);
	releaseOpenCLKernel(getImpl().clMagnitudeKernel2);
	releaseOpenCLProgram(getImpl().clMagnitudeProgram);
	return;
#endif
}


void sig_chain::OclContext::releaseMagnitudeHistogramKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLKernel(getImpl().clHistogramKernel);
	releaseOpenCLProgram(getImpl().clHistogramProgram);
	return;
#endif
}


void sig_chain::OclContext::releaseAdaptiveGrayScaleKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLKernel(getImpl().clGrayScaleOutputKernel);
	releaseOpenCLProgram(getImpl().clGrayScaleProgram);
	return;
#endif
}


void sig_chain::OclContext::releaseIntensityAmplitudeKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLKernel(getImpl().clAmplitudeOutputKernel);
	releaseOpenCLProgram(getImpl().clAmplitudeProgram);
	return;
#endif
}


void sig_chain::OclContext::releaseAxialProjectionKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLKernel(getImpl().clProjectionKernel);
	releaseOpenCLProgram(getImpl().clProjectionProgram);
	return;
#endif
}


void sig_chain::OclContext::releaseFullRangeKernel(void)
{
#ifndef _NCLFFT
	releaseOpenCLKernel(getImpl().clFullRangeMovingKernel);
	releaseOpenCLKernel(getImpl().clFullRangeFlattenKernel);
	releaseOpenCLKernel(getImpl().clFullRangeMaskKernel);
	releaseOpenCLKernel(getImpl().clFullRangePhaseKernel);
	releaseOpenCLProgram(getImpl().clFullRangeProgram);
	return;
#endif
}


OclContext::OclContextImpl & sig_chain::OclContext::getImpl(void)
{
	return *d_ptr;
}
