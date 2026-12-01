#include "pch.h"
#include "Galvanometer.h"
#include "MainBoard.h"
#include "UsbComm.h"
#include "TraceProfile.h"

#include <atomic>
#include <functional>
#include <vector>

#include "wso_board.h"

using namespace wso_device;
using namespace wso_board;

// The position functions index their coefficient arrays by degree, highest power first.
static_assert(GALVANO_POSITION_RETINA_COEFFS_SIZE == GALVANO_POSITION_RETINA_DEGREE + 1,
	"Retina position function needs degree + 1 coefficients");
static_assert(GALVANO_POSITION_CORNEA_COEFFS_SIZE == GALVANO_POSITION_CORNEA_DEGREE + 1,
	"Cornea position function needs degree + 1 coefficients");


struct Galvanometer::GalvanometerImpl
{
	MainBoard* board;
	bool initiated;

	double scaleX;
	double scaleY;
	int offsetX;
	int offsetY;
	float timeStep;
	std::uint32_t timeDelay;

	std::uint32_t forePadds[3];
	std::uint32_t postPadds[3];

	double retinaPositionFunctionCoeffsX[GALVANO_POSITION_RETINA_COEFFS_SIZE];
	double corneaPositionFunctionCoeffsX[GALVANO_POSITION_CORNEA_COEFFS_SIZE];
	double retinaPositionFunctionCoeffsY[GALVANO_POSITION_RETINA_COEFFS_SIZE];
	double corneaPositionFunctionCoeffsY[GALVANO_POSITION_CORNEA_COEFFS_SIZE];

	vector<TraceProfile> traceProfiles;

	// Set while the board runs the reference phase ramp, so that scans which never use
	// full range send no phase commands at all.
	std::atomic<bool> phaseControlEnabled;

	GalvanometerImpl() : board(nullptr), initiated(false),
		scaleX(1.0), scaleY(1.0), offsetX(0), offsetY(0),
		timeStep(0.0f), timeDelay(0), phaseControlEnabled(false)
	{
		traceProfiles = vector<TraceProfile>(TRAJECT_NUMBER_OF_PROFILES);

		forePadds[0] = TRIGGER_FORE_PADDING_POINTS_AT_NORMAL;
		forePadds[1] = TRIGGER_FORE_PADDING_POINTS_AT_FASTER;
		forePadds[2] = TRIGGER_FORE_PADDING_POINTS_AT_FASTEST;

		postPadds[0] = TRIGGER_POST_PADDING_POINTS_AT_NORMAL;
		postPadds[1] = TRIGGER_POST_PADDING_POINTS_AT_FASTER;
		postPadds[2] = TRIGGER_POST_PADDING_POINTS_AT_FASTEST;
	}
};


Galvanometer::Galvanometer(MainBoard* board) :
	d_ptr(make_unique<GalvanometerImpl>())
{
	impl().board = board;
}


Galvanometer::~Galvanometer()
{
}

// Copy constructor and assignment by const reference are not allowed here 
// becuase the innert implementation struct has unique_ptr member for exclusive-ownership.
// It needs additional defintion of copy constructor and assignment for the struct to resolve 
// the situation. 
wso_device::Galvanometer::Galvanometer(Galvanometer&& rhs) = default;
Galvanometer& wso_device::Galvanometer::operator=(Galvanometer&& rhs) = default;


void wso_device::Galvanometer::initializeGalvanometer(void)
{
	impl().initiated = true;

	/*
	double xRetinaCoeffs[GALVANO_POSITION_RETINA_COEFFS_SIZE] = {
		1.4410187436827788e-06, -9.7133441484331052e-20, -0.00011985701023880836, 6.4674054049174615e-18, 0.0028552466717464307, -1.0430290493911516e-16, 0.66944698562503657, 1.8456898150141549e-16
	};

	double yRetinaCoeffs[GALVANO_POSITION_RETINA_COEFFS_SIZE] = {
		1.4623770940168971e-06, -6.9165776219763975e-20, -0.00012335554136967943, 3.6829185051551137e-18, 0.0028881275879500323, -5.9318454642637446e-17, 0.68738835283477329, 8.4979040753390628e-17
	};

	double xCorneaCoeffs[GALVANO_POSITION_CORNEA_COEFFS_SIZE] = {
		2.8877598008545472e-07, -5.2958064497304126e-20, 1.733657564647471e-05, -9.3165194010950477e-19, 0.0017106442380195397, 2.9964659245129259e-17, 0.53901998508231752, -1.8046256185991158e-17
	};

	double yCorneaCoeffs[GALVANO_POSITION_CORNEA_COEFFS_SIZE] = {
		3.9484961372912463e-07, 3.8841787253834272e-19, 1.3405609824851101e-05, -1.6076132093176448e-17, 0.0017142318572031768, 1.5137119801673921e-16, 0.52497030846982484, -3.6192091564353036e-17
	};
	*/

	// Previous retina coefficients: 5 terms (4th degree), from when the coefficient arrays held 5 values.
	/*
	double xRetinaCoeffs[GALVANO_POSITION_RETINA_COEFFS_SIZE] = {
		-4e-05, -2e-05, 0.0007, 0.6045, 0.0016
	};

	double yRetinaCoeffs[GALVANO_POSITION_RETINA_COEFFS_SIZE] = {
		2e-05, -0.0001, -0.0006, 0.6033, -0.0002
	};
	*/

	// 5th-degree fit, highest power first: retina arc position (mm) -> galvo mechanical angle (deg).
	// Fitted on the Zemax folded-path sweep in LSO_OCT_Galvo_Retina_Anterior_Final.xlsx
	// (retina radius 12 mm, galvo within +/-3.8 deg). Valid for +/-12.4 mm in X and +/-12.2 mm in Y.
	// The sweep is odd-symmetric, so the even and constant terms are zero.
	double xRetinaCoeffs[GALVANO_POSITION_RETINA_COEFFS_SIZE] = {
		2.365640477080e-07, 0.0, -1.238468112816e-04, 0.0, 3.192687701167e-01, 0.0
	};

	double yRetinaCoeffs[GALVANO_POSITION_RETINA_COEFFS_SIZE] = {
		2.979560350442e-07, 0.0, -1.374673726801e-04, 0.0, 3.253257122203e-01, 0.0
	};

	// The cornea fits are 4th degree; the leading 0.0 is the unused 5th-degree term.
	double xCorneaCoeffs[GALVANO_POSITION_CORNEA_COEFFS_SIZE] = {
		0.0, 5e-6, 0.0003, -0.0008, 0.4676, 0.0097
	};

	double yCorneaCoeffs[GALVANO_POSITION_CORNEA_COEFFS_SIZE] = {
		0.0, 5e-06, 0.0003, -3e-05, 0.4647, -0.0048
	};

	setRetinaPositionFunctionCoefficientsX(xRetinaCoeffs);
	setRetinaPositionFunctionCoefficientsY(yRetinaCoeffs);
	setCorneaPositionFunctionCoefficientsX(xCorneaCoeffs);
	setCorneaPositionFunctionCoefficientsY(yCorneaCoeffs);
	return;
}


bool wso_device::Galvanometer::isInitiated(void) const
{
	return impl().initiated;
}


short wso_device::Galvanometer::getStepXat(float mm, bool cornea)
{
	if (cornea) {
		return getStepXatCornea(mm);
	}
	else {
		return getStepXatRetina(mm);
	}
}


short wso_device::Galvanometer::getStepXatRetina(float mm)
{
	double pos;
	double angle = 0.0;
	int degree = GALVANO_POSITION_RETINA_DEGREE;

	pos = mm * impl().scaleX;
	for (int i = 0; i <= degree; i++) {
		angle += (pow(pos, i) * impl().retinaPositionFunctionCoeffsX[degree - i]);
	}

	//angle = pos;
	int nStep = (int)(floor(((angle / 5.0) * GALVANO_STEP_RANGE_HALF) + 0.5));
	nStep += impl().offsetX;

	short sStep = (short)(max(min(nStep, GALVANO_STEP_RANGE_MAX), GALVANO_STEP_RANGE_MIN));
	return sStep;
}


short wso_device::Galvanometer::getStepXatCornea(float mm)
{
	double pos;
	double angle = 0.0;
	int degree = GALVANO_POSITION_CORNEA_DEGREE;

	pos = mm * impl().scaleX;
	for (int i = 0; i <= degree; i++) {
		angle += (pow(pos, i) * impl().corneaPositionFunctionCoeffsX[degree - i]);
	}

	int nStep = (int)(floor(((angle / 5.0) * GALVANO_STEP_RANGE_HALF) + 0.5));
	nStep += impl().offsetX;

	short sStep = (short)(max(min(nStep, GALVANO_STEP_RANGE_MAX), GALVANO_STEP_RANGE_MIN));
	return sStep;
}


short wso_device::Galvanometer::getStepYat(float mm, bool cornea)
{
	if (cornea) {
		return getStepYatCornea(mm);
	}
	else {
		return getStepYatRetina(mm);
	}
}


short wso_device::Galvanometer::getStepYatRetina(float mm)
{
	double pos;
	double angle = 0.0;
	int degree = GALVANO_POSITION_RETINA_DEGREE;

	pos = mm * impl().scaleY;
	for (int i = 0; i <= degree; i++) {
		angle += (pow(pos, i) * impl().retinaPositionFunctionCoeffsY[degree - i]);
	}

	//angle = pos;
	int nStep = (int)(floor(((angle / 5.0) * GALVANO_STEP_RANGE_HALF) + 0.5));
	nStep += impl().offsetY;

	short sStep = (short)(max(min(nStep, GALVANO_STEP_RANGE_MAX), GALVANO_STEP_RANGE_MIN));
	return sStep;
}


short wso_device::Galvanometer::getStepYatCornea(float mm)
{
	double pos;
	double angle = 0.0;
	int degree = GALVANO_POSITION_CORNEA_DEGREE;

	pos = mm * impl().scaleY;
	for (int i = 0; i <= degree; i++) {
		angle += (pow(pos, i) * impl().corneaPositionFunctionCoeffsY[degree - i]);
	}

	int nStep = (int)(floor(((angle / 5.0) * GALVANO_STEP_RANGE_HALF) + 0.5));
	nStep += impl().offsetY;

	short sStep = (short)(max(min(nStep, GALVANO_STEP_RANGE_MAX), GALVANO_STEP_RANGE_MIN));
	return sStep;
}


void wso_device::Galvanometer::setScaleX(double scale)
{
	impl().scaleX = scale;
	return;
}


void wso_device::Galvanometer::setScaleY(double scale)
{
	impl().scaleY = scale;
	return;
}


void wso_device::Galvanometer::setTriggerTimeStep(float timeStep)
{
	impl().timeStep = timeStep;
	return;
}


void wso_device::Galvanometer::setTriggerTimeDelay(std::uint32_t timeDelay)
{
	impl().timeDelay = timeDelay;
	return;
}


void wso_device::Galvanometer::setTriggerForePaddings(OctScanSpeed speed, std::uint32_t padds)
{
	int index = (speed == OctScanSpeed::SLOWER ? 0 : (speed == OctScanSpeed::NORMAL ? 1 : 2));
	impl().forePadds[index] = padds;
	return;
}


void wso_device::Galvanometer::setTriggerPostPaddings(OctScanSpeed speed, std::uint32_t padds)
{
	int index = (speed == OctScanSpeed::SLOWER ? 0 : (speed == OctScanSpeed::NORMAL ? 1 : 2));
	impl().postPadds[index] = padds;
	return;
}


float wso_device::Galvanometer::getTriggerTimeStep(void)
{
	return impl().timeStep;
}


std::uint32_t wso_device::Galvanometer::getTriggerTimeDelay(void)
{
	return impl().timeDelay;
}


std::uint32_t wso_device::Galvanometer::getTriggerForePaddings(OctScanSpeed speed)
{
	int index = (speed == OctScanSpeed::SLOWER ? 0 : (speed == OctScanSpeed::NORMAL ? 1 : 2));
	return impl().forePadds[index];
}


std::uint32_t wso_device::Galvanometer::getTriggerPostPaddings(OctScanSpeed speed)
{
	int index = (speed == OctScanSpeed::SLOWER ? 0 : (speed == OctScanSpeed::NORMAL ? 1 : 2));
	return impl().forePadds[index];
}


void wso_device::Galvanometer::setRetinaPositionFunctionCoefficientsX(double coeffs[GALVANO_POSITION_RETINA_COEFFS_SIZE])
{
	for (int i = 0; i < GALVANO_POSITION_RETINA_COEFFS_SIZE; i++) {
		impl().retinaPositionFunctionCoeffsX[i] = coeffs[i];
	}
	return;
}


void wso_device::Galvanometer::setCorneaPositionFunctionCoefficientsX(double coeffs[GALVANO_POSITION_CORNEA_COEFFS_SIZE])
{
	for (int i = 0; i < GALVANO_POSITION_CORNEA_COEFFS_SIZE; i++) {
		impl().corneaPositionFunctionCoeffsX[i] = coeffs[i];
	}
	return;
}


void wso_device::Galvanometer::setRetinaPositionFunctionCoefficientsY(double coeffs[GALVANO_POSITION_RETINA_COEFFS_SIZE])
{
	for (int i = 0; i < GALVANO_POSITION_RETINA_COEFFS_SIZE; i++) {
		impl().retinaPositionFunctionCoeffsY[i] = coeffs[i];
	}
	return;
}


void wso_device::Galvanometer::setCorneaPositionFunctionCoefficientsY(double coeffs[GALVANO_POSITION_CORNEA_COEFFS_SIZE])
{
	for (int i = 0; i < GALVANO_POSITION_CORNEA_COEFFS_SIZE; i++) {
		impl().corneaPositionFunctionCoeffsY[i] = coeffs[i];
	}
	return;
}


TraceProfile* wso_device::Galvanometer::getTraceProfile(int traceId)
{
	if (traceId < 0 || traceId >= TRAJECT_NUMBER_OF_PROFILES) {
		return nullptr;
	}
	return &impl().traceProfiles[traceId];
}


bool wso_device::Galvanometer::setTraceProfile(int traceId, short forePadd, short numPoints, short postPadd, short numRepeats)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}

	int totalCount = forePadd + numPoints + postPadd;

	profile->setNumberOfRepeats(numRepeats);
	profile->setSampleSize(totalCount);
	profile->setTriggerStartIndex(forePadd);
	profile->setTriggerCount(numPoints);

	TrajectoryProfileParam params;
	profile->getTrajectoryProfileParam(params);

	MainBoard* board = getMainBoard();
	UsbComm& usbComm = board->getUsbComm();

	if (auto* hbs = getMainBoard()->getHbsDataProfile(); usbComm.writeTrajectoryParam(traceId, &params, hbs->getHbsTableDescriptor())) {
		return true;
	}
	LogD() << "Galvanometer::setTraceProfile() failed!";
	return false;
}


bool wso_device::Galvanometer::setTraceProfile(int traceId, short forePadd, short numPoints, short postPadd, short numRepeats, float timeStep, uint32_t timeDelay)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}
	if (timeStep <= 0.0f) {
		return false;
	}

	int totalCount = forePadd + numPoints + postPadd;
	int startIndex = forePadd + (int)(GALVANO_RESP_TIME_IN_US / timeStep);

	profile->setNumberOfRepeats(numRepeats);
	profile->setSampleSize(totalCount);
	profile->setTriggerStartIndex(startIndex);
	profile->setTriggerCount(numPoints);
	profile->setTimeStepInUs(timeStep);
	profile->setTriggerDelay(timeDelay);

	TrajectoryProfileParam param;
	profile->getTrajectoryProfileParam(param);

	MainBoard* board = getMainBoard();
	UsbComm& usbComm = board->getUsbComm();

	if (auto* hbs = getMainBoard()->getHbsDataProfile(); usbComm.writeTrajectoryParam(traceId, &param, hbs->getHbsTableDescriptor())) {
		return true;
	}
	LogD() << "Galvanometer::setTraceProfile() failed!";
	return false;
}


bool wso_device::Galvanometer::setTracePositionsX(int traceId, short* posXs, short count)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}

	if (count <= 0) {
		return false;
	}

	short* buff = profile->getPositionsX();
	memcpy(buff, posXs, sizeof(short) * count);

	MainBoard* board = getMainBoard();
	UsbComm& usbComm = board->getUsbComm();

	if (auto* hbs = getMainBoard()->getHbsDataProfile(); usbComm.writeTrajectoryPositionsX(traceId, buff, count, hbs->getHbsTableDescriptor())) {
		return true;
	}
	LogD() << "Galvanometer::setTracePositionsX() failed!";
	return false;
}


bool wso_device::Galvanometer::setTracePositionsY(int traceId, short* posYs, short count)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}

	if (count <= 0) {
		return false;
	}

	short* buff = profile->getPositionsY();
	memcpy(buff, posYs, sizeof(short) * count);

	MainBoard* board = getMainBoard();
	UsbComm& usbComm = board->getUsbComm();

	if (auto* hbs = getMainBoard()->getHbsDataProfile(); usbComm.writeTrajectoryPositionsY(traceId, buff, count, hbs->getHbsTableDescriptor())) {
		return true;
	}
	LogD() << "Galvanometer::setTracePositionsY() failed!";
	return false;
}


bool wso_device::Galvanometer::setPhaseControl(int traceId, const OctFullRangeParam& param)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr || !param.isValid()) {
		LogD() << "Galvanometer::setPhaseControl() invalid arguments!, traceId: " << traceId;
		return false;
	}

	// The board steps the phase DAC once per position sample over the whole trajectory,
	// fore paddings included, so the ramp is described in sample indices of the trace
	// rather than in camera triggers.
	TrajectoryProfileParam traj;
	profile->getTrajectoryProfileParam(traj);

	const int interval = (traj.cam_trig_itv > 0 ? traj.cam_trig_itv : 1);
	const int endIndex = traj.sample_size - 1;

	// The ramp runs a few samples past the last camera trigger, but never past the end of
	// the trajectory: a short line has fewer post padding samples than that margin.
	const int lastTrigger = traj.trig_st_index + (traj.cam_trig_cnt - 1) * interval;
	const int rampEnd = lastTrigger + OCT_FULL_RANGE_PHASE_INC_COUNT_MARGIN;
	const int incCount = (rampEnd < endIndex ? rampEnd : endIndex);
	const int lastPhase = param.phaseBase + param.phaseInc * incCount;

	if (traj.cam_trig_cnt <= 0 || endIndex <= 1 || incCount > UINT16_MAX) {
		LogD() << "Galvanometer::setPhaseControl() invalid trace profile!, traceId: " << traceId << ", samples: " << traj.sample_size << ", triggers: " << traj.cam_trig_cnt;
		return false;
	}
	if (lastPhase < INT16_MIN || lastPhase > INT16_MAX) {
		LogD() << "Galvanometer::setPhaseControl() phase ramp out of DAC range!, base: " << param.phaseBase << ", inc: " << param.phaseInc << ", count: " << incCount << ", last: " << lastPhase;
		return false;
	}

	HbsOctPhaseControl ctrl{};
	ctrl.Base_phase = static_cast<std::int16_t>(param.phaseBase);
	ctrl.Phase_inc = static_cast<std::int16_t>(param.phaseInc);
	ctrl.start_phase_trig_index = 1;
	ctrl.end_phase_trig_index = static_cast<std::uint16_t>(endIndex);
	ctrl.trig_delay_cnt = static_cast<std::uint32_t>(param.trigDelayCount);
	ctrl.end_phase_wait_time_us = static_cast<std::uint32_t>(param.endPhaseWaitTimeUs);
	ctrl.phase_origin_slew_time_us = static_cast<std::uint16_t>(param.phaseOriginSlewTimeUs);
	ctrl.phase_inc_count = static_cast<std::uint16_t>(incCount);

	MainBoard* board = getMainBoard();
	UsbComm& usbComm = board->getUsbComm();

	if (auto* hbs = board->getHbsDataProfile(); !usbComm.writeOctPhaseControl(&ctrl, hbs->getHbsTableDescriptor())) {
		LogD() << "Galvanometer::setPhaseControl() failed to write phase control table!";
		return false;
	}
	if (!usbComm.OctReferencePhaseControl(1)) {
		LogD() << "Galvanometer::setPhaseControl() failed to enable phase control!";
		return false;
	}

	impl().phaseControlEnabled = true;
	LogD() << "Phase control enabled, trace-id: " << traceId << ", base: " << param.phaseBase << ", inc: " << param.phaseInc
		<< ", inc-count: " << incCount << ", last-trigger: " << lastTrigger << ", end-index: " << endIndex << ", last-phase: " << lastPhase
		<< ", end-wait: " << param.endPhaseWaitTimeUs << ", slew: " << param.phaseOriginSlewTimeUs;
	return true;
}


bool wso_device::Galvanometer::clearPhaseControl(void)
{
	if (!isInitiated()) {
		return false;
	}
	if (!isPhaseControlEnabled()) {
		return true;
	}

	// Stop the ramp first, then park the phase galvo at its neutral code.
	UsbComm& usbComm = getMainBoard()->getUsbComm();
	bool res = usbComm.OctReferencePhaseControl(0);
	res = usbComm.OctSetReferencePhase(0) && res;

	impl().phaseControlEnabled = false;
	if (!res) {
		LogD() << "Galvanometer::clearPhaseControl() failed!";
	}
	else {
		LogD() << "Phase control disabled";
	}
	return res;
}


bool wso_device::Galvanometer::isPhaseControlEnabled(void) const
{
	return impl().phaseControlEnabled;
}


bool wso_device::Galvanometer::buildTracePositionsX(EyeSide eyeSide, short forePadd, short numPoints, short postPadd,
	float start, float close, bool cornea, bool circle, short* buffer, short* count)
{
	if (!isInitiated()) {
		return false;
	}

	int totalCount = forePadd + numPoints + postPadd;
	int startIndex = forePadd;

	TraceProfile profile;
	profile.setSampleSize(totalCount);
	profile.setTriggerStartIndex(startIndex);
	profile.setTriggerCount(numPoints);

	short index = 0;

	if (!circle)
	{
		double interval = double(close - start) / (profile.getTriggerCount() - 1);
		int startIdx = profile.getTriggerStartIndex() * -1;
		int closeIdx = profile.getSampleSize() + startIdx;

		for (int i = startIdx; i < closeIdx; i++) {
			buffer[index] = getStepXat(start + (float)(interval * i), cornea);
			index++;
			// LogD() << "x" << i << " : " << buff[count - 1];
		}
	}
	else
	{
		double radius = fabs(close - start) * 0.5;
		double center = (close + start) * 0.5;
		double angle = 360.0 / numPoints;

		int startIdx = profile.getTriggerStartIndex() * -1;
		int closeIdx = profile.getSampleSize() + startIdx;

		float position;
		double degree, radian;
		int direction = 1; //  (eyeSide == EyeSide::OD ? +1 : -1);
		for (int i = startIdx; i < closeIdx; i++) {
			degree = i * angle;
			radian = degreeToRadian(degree);
			position = (float)((radius * sin(radian) * direction) + center);
			buffer[index] = getStepXat(position, cornea);
			index++;
		}
	}
	*count = index;
	return true;
}


bool wso_device::Galvanometer::buildTracePositionsY(EyeSide eyeSide, short forePadd, short numPoints, short postPadd,
	float start, float close, bool cornea, bool circle, short* buffer, short* count)
{
	if (!isInitiated()) {
		return false;
	}

	int totalCount = forePadd + numPoints + postPadd;
	int startIndex = forePadd;

	TraceProfile profile;
	profile.setSampleSize(totalCount);
	profile.setTriggerStartIndex(startIndex);
	profile.setTriggerCount(numPoints);

	short index = 0;

	if (!circle)
	{
		double interval = double(close - start) / (profile.getTriggerCount() - 1);
		int startIdx = profile.getTriggerStartIndex() * -1;
		int closeIdx = profile.getSampleSize() + startIdx;

		for (int i = startIdx; i < closeIdx; i++) {
			buffer[index] = getStepYat(start + (float)(interval * i), cornea);
			index++;
			// LogD() << "y" << i << " : " << buff[count - 1];
		}
	}
	else {
		double radius = fabs(close - start) * 0.5;
		double center = (close + start) * 0.5;
		double angle = 360.0 / numPoints;

		int startIdx = profile.getTriggerStartIndex() * -1;
		int closeIdx = profile.getSampleSize() + startIdx;

		float position;
		double degree, radian;
		int direction = (eyeSide == EyeSide::OD ? +1 : -1);
		for (int i = startIdx; i < closeIdx; i++) {
			degree = i * angle;
			radian = degreeToRadian(degree);
			position = (float)((radius * cos(radian) * direction) + center);
			buffer[index] = getStepYat(position, cornea);
			index++;
		}
	}
	*count = index;
	return true;
}


bool wso_device::Galvanometer::scanMoveXY(int traceId)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}

	UsbComm& usbComm = getMainBoard()->getUsbComm();
	if (usbComm.GalvanoScanXY(traceId, traceId)) {
		return true;
	}
	LogD() << "Galvanometer::scanMoveXY() failed!";
	return false;
}


bool wso_device::Galvanometer::scanRepeatX(int traceId, int repeats, short offsetX, short offsetY)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}

	UsbComm& usbComm = getMainBoard()->getUsbComm();
	if (usbComm.GalvanoRasterX(traceId, repeats, offsetX, offsetY)) {
		return true;
	}
	return false;
}


bool wso_device::Galvanometer::scanRepeatY(int traceId, int repeats, short offsetX, short offsetY)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}

	UsbComm& usbComm = getMainBoard()->getUsbComm();
	if (usbComm.GalvanoRasterY(traceId, repeats, offsetX, offsetY)) {
		return true;
	}
	return false;
}


bool wso_device::Galvanometer::scanRepeatFastX(int traceId, int repeats, short offsetX, short offsetY)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}

	UsbComm& usbComm = getMainBoard()->getUsbComm();
	if (usbComm.GalvanoRasterFastX(traceId, repeats, offsetX, offsetY)) {
		return true;
	}
	return false;
}


bool wso_device::Galvanometer::scanRepeatFastY(int traceId, int repeats, short offsetX, short offsetY)
{
	if (!isInitiated()) {
		return false;
	}

	TraceProfile* profile = getTraceProfile(traceId);
	if (profile == nullptr) {
		return false;
	}

	UsbComm& usbComm = getMainBoard()->getUsbComm();
	if (usbComm.GalvanoRasterFastY(traceId, repeats, offsetX, offsetY)) {
		return true;
	}
	return false;
}


bool wso_device::Galvanometer::slewMoveXY(float xpos, float ypos, bool cornea)
{
	if (!isInitiated()) {
		return false;
	}

	short xStep = getStepXat(xpos, cornea);
	short yStep = getStepYat(ypos, cornea);

	UsbComm& usbComm = getMainBoard()->getUsbComm();
	if (usbComm.GalvanoSlewXY(xStep, yStep)) {
		return true;
	}
	return false;
}


bool wso_device::Galvanometer::slewMoveXY(short xpos, short ypos)
{
	UsbComm& usbComm = getMainBoard()->getUsbComm();
	if (usbComm.GalvanoSlewXY(xpos, ypos)) {
		return true;
	}
	return false;
}


Galvanometer::GalvanometerImpl& wso_device::Galvanometer::impl(void) const
{
	return *d_ptr;
}


MainBoard* wso_device::Galvanometer::getMainBoard(void) const
{
	return impl().board;
}



