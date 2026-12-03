#include "pch.h"
#include "OctoPlusCamera.h"
#include "OctoPlus.h"


#include <atomic>
#include <functional>
#include <mutex>

using namespace oct_grab;
using namespace std;


struct OctoPlusCamera::OctoPlusCameraImpl
{
};


namespace
{
	// The 7.8 us line period of the FASTER level goes with 11-bit output, so the depth is
	// lowered before the period shortens and raised only after it has lengthened.
	bool applyScanSpeed(float linePeriodUs, float exposureUs, EOutputMode outputMode)
	{
		const bool lowerDepth = (outputMode == EOutputMode::Mode_Pixel_11bit);

		if (lowerDepth && !OctoPlus::setOutputMode(outputMode)) {
			return false;
		}
		if (!OctoPlus::setLinePeriod(linePeriodUs)) {
			return false;
		}
		if (!OctoPlus::setExposureTime(exposureUs)) {
			return false;
		}
		if (!lowerDepth && !OctoPlus::setOutputMode(outputMode)) {
			return false;
		}

		EOutputMode applied = EOutputMode::Mode_Pixel_Unknown;
		if (!OctoPlus::getOutputMode(&applied) || applied != outputMode) {
			LogD() << "Usb cmos camera output mode not applied: " << getStringOutputMode(outputMode);
			return false;
		}
		return true;
	}
}


OctoPlusCamera::OctoPlusCamera() :
	d_ptr(make_unique<OctoPlusCameraImpl>())
{
}


oct_grab::OctoPlusCamera::~OctoPlusCamera()
{
}


// Copy constructor and assignment by const reference are not allowed here 
// becuase the innert implementation struct has unique_ptr member for exclusive-ownership.
// It needs additional defintion of copy constructor and assignment for the struct to resolve 
// the situation. 
oct_grab::OctoPlusCamera::OctoPlusCamera(OctoPlusCamera && rhs) = default;
OctoPlusCamera & oct_grab::OctoPlusCamera::operator=(OctoPlusCamera && rhs) = default;



bool oct_grab::OctoPlusCamera::openLineCamera(Usb3Grabber* grabber)
{
	if (!OctoPlus::isLibraryInitialized()) {
		if (!OctoPlus::initializeLibrary()) {
			LogD() << "Usb cmos camera init failed!";
			return false;
		}
	}

	if (!OctoPlus::openLineCamera()) {
		LogD() << "Usb cmos camera open failed!";
		return false;
	}
	else {
		OctoPlus::setTriggerMode(ETriggerMode::Mode_ExternalLineTrigger_ProgrammableExposure);

		ostringstream msg;
		double exposTime;
		OctoPlus::getExposureTime(&exposTime);
		msg << "Octo plus exposure time: " << exposTime;

		double period;
		OctoPlus::getLinePeriod(&period);
		msg << ", line period: " << period;

		double dgain;
		OctoPlus::getDigitalGain(&dgain);
		msg << ", digital gain: " << dgain;

		double again;
		OctoPlus::getAnalogGain(&again);
		msg << ", analog gain: " << again;
		LogD() << msg.str();

		msg.str("");  msg.clear();
		msg << "Trigger mode: " << OctoPlus::getTriggerMode();
		LogD() << msg.str();

		msg.str(""); msg.clear();
		msg << "Output mode: " << OctoPlus::getOutputMode();
		LogD() << msg.str();

		msg.str(""); msg.clear();
		msg << "Buffer type: " << OctoPlus::getBufferType();
		LogD() << msg.str();

		msg.str(""); msg.clear();
		msg << "Circular buffer: " << OctoPlus::isEnabledCircularBuffer();
		LogD() << msg.str();

		OctoPlus::setupUsb3Grabber(grabber);
		LogD() << "Usb cmos camera init ... ok!";

		setGrabber(grabber);
		return true;
	}
}

bool oct_grab::OctoPlusCamera::closeLineCamera(void)
{
	if (OctoPlus::isLibraryInitialized()) {
		OctoPlus::closeLineCamera();
		OctoPlus::releaseLibrary();
	}
	return true;
}

bool oct_grab::OctoPlusCamera::startAcquisition(bool init)
{
	bool rets = OctoPlus::startAcquisition(init);
	return rets;
}

bool oct_grab::OctoPlusCamera::cancelAcquisition(void)
{
	OctoPlus::cancelAcquisition();
	return true;
}

bool oct_grab::OctoPlusCamera::updateFrameHeight(int height)
{
	if (OctoPlus::getImageHeight() == height) {
		return true;
	}
	if (height <= 0 || height > GRABBER_BUFFER_Y_SIZE_MAX) {
		LogD() << "Usb cmos camera frame height out of range: " << height;
		return false;
	}
	if (OctoPlus::isLineCameraGrabbing()) {
		OctoPlus::cancelAcquisition();
	}

	// A grab reads every frame out as it arrives, so a short pool is enough for tall frames.
	int numOfBuffer = GRABBER_BUFFER_COUNT;
	if (height > 4096) {
		numOfBuffer = GRABBER_BUFFER_COUNT_OVER_4096_LINES;
	}
	else if (height > 2048) {
		numOfBuffer = GRABBER_BUFFER_COUNT_OVER_2048_LINES;
	}

	if (!OctoPlus::updateImageParameters(height, numOfBuffer)) {
		return false;
	}
	return true;
}

bool oct_grab::OctoPlusCamera::setExposureToSlowSpeed(void)
{
	return applyScanSpeed(OCT_TRIGGER_TIME_STEP_US_SLOW, OCT_LINE_CAMERA_EXPOSURE_US_SLOW, EOutputMode::Mode_Pixel_12bit);
}

bool oct_grab::OctoPlusCamera::setExposureToNormalSpeed(void)
{
	return applyScanSpeed(OCT_TRIGGER_TIME_STEP_US_NORMAL, OCT_LINE_CAMERA_EXPOSURE_US_NORMAL, EOutputMode::Mode_Pixel_12bit);
}

bool oct_grab::OctoPlusCamera::setExposureToFastSpeed(void)
{
	return applyScanSpeed(OCT_TRIGGER_TIME_STEP_US_FAST, OCT_LINE_CAMERA_EXPOSURE_US_FAST, EOutputMode::Mode_Pixel_12bit);
}

bool oct_grab::OctoPlusCamera::setExposureToFasterSpeed(void)
{
	return applyScanSpeed(OCT_TRIGGER_TIME_STEP_US_FASTER, OCT_LINE_CAMERA_EXPOSURE_US_FASTER, EOutputMode::Mode_Pixel_11bit);
}

bool oct_grab::OctoPlusCamera::setExposureTime(float expTime)
{
	if (!OctoPlus::setExposureTime(expTime)) {
		return false;
	}
	return true;
}

float oct_grab::OctoPlusCamera::getExposureTime(void)
{
	double expTime;
	if (!OctoPlus::getExposureTime(&expTime)) {
		return 0.0f;
	}
	return (float)expTime;
}

bool oct_grab::OctoPlusCamera::acquirePreviewImages(std::vector<int> bufferIds)
{
	bool retv = OctoPlus::acquirePreviewImages(bufferIds);
	return retv;
}

bool oct_grab::OctoPlusCamera::acquireMeasureImages(std::vector<int> bufferIds)
{
	bool retv = OctoPlus::acquireMeasureImages(bufferIds);
	return retv;
}

bool oct_grab::OctoPlusCamera::acquireEnfaceImages(std::vector<int> bufferIds)
{
	bool retv = OctoPlus::acquireEnfaceImages(bufferIds);
	return retv;
}


OctoPlusCamera::OctoPlusCameraImpl & oct_grab::OctoPlusCamera::impl(void) const
{
	return *d_ptr;
}
