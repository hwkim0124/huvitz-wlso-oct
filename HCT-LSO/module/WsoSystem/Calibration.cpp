#include "pch.h"
#include "Calibration.h"
#include "Hardware.h"
#include "HbsDataProfile.h"

using namespace wso_system;
using namespace std;


std::mutex Calibration::singleMutex_;


struct Calibration::CalibrationImpl
{
	CalibrationImpl() {
		initializeCalibrationImpl();
	}

	void initializeCalibrationImpl(void) {}
};



wso_system::Calibration::Calibration() :
	d_ptr(std::make_unique<CalibrationImpl>())
{}


wso_system::Calibration::~Calibration()
{}


Calibration* wso_system::Calibration::getInstance(void)
{
	// Instance is constructed by public static method.
	// Static local variable initialization is thread-safe 
	// and will be initailized only once. 
	static Calibration instance;
	return &instance;
}

bool wso_system::Calibration::loadSystemCalibration(bool fetch, int region)
{
	if (!loadMotorSetupCalibration(fetch, region)) {
		return false;
	}
	if (!loadOctParamsCalibration(fetch, region)) {
		return false;
	}
	if (!loadLedSourceCalibration(fetch, region)) {
		return false;
	}
	if (!loadOctGalvanoCalibration(fetch, region)) {
		return false;
	}
	if (!loadDeviceConfigCalibration(fetch, region)) {
		return false;
	}

	// Optional block: left at defaults when the firmware has none or it is not programmed.
	loadLsoSlitCalibration(fetch, region);

	/*
	if (!loadStepMotorsCalibration(fetch, region)) {
		return false;
	}
	if (!loadFactorySetup2Calibration(fetch, region)) {
		return false;
	}
	*/
	return true;
}

bool wso_system::Calibration::saveSystemCalibration(bool write, int region)
{
	if (!saveMotorSetupCalibration(write, region)) {
		return false;
	}
	if (!saveOctParamsCalibration(write, region)) {
		return false;
	}
	if (!saveLedSourceCalibration(write, region)) {
		return false;
	}
	if (!saveOctGalvanoCalibration(write, region)) {
		return false;
	}
	if (!saveDeviceConfigCalibration(write, region)) {
		return false;
	}

	// Optional block: skipped on firmware without a matching block 6.
	auto* board = Hardware::getInstance()->getMainBoard();
	if (HbsLsoSlitUtil::isBlockSupported(board ? board->getHbsDataProfile() : nullptr)) {
		if (!saveLsoSlitCalibration(write, region)) {
			return false;
		}
	}
	else {
		WsoLogWarn("LSO slit calibration block not supported by firmware, save skipped.");
	}

	/*
	if (!saveStepMotorsCalibration(write, region)) {
		return false;
	}
	if (!saveFactorySetup2Calibration(write, region)) {
		return false;
	}
	*/
	return true;
}

namespace {
	// Re-applying calibration must not switch a lamp on. In this device model the intensity IS
	// the on/off state (turnLightOff() writes 0, isLightOn() == intensity > 0), so writing the
	// calibrated value into a dark lamp both lights it and makes the Light Control panel report
	// it as on at that value. Load the value, then put a lamp that was off back to off -
	// turnLightOff() keeps the loaded value as the remembered one, so the next turn-on still
	// uses the calibrated intensity.
	void loadLightCalibKeepingState(wso_device::LightLed* led)
	{
		if (led == nullptr) {
			return;
		}
		const bool wasOn = led->isLightOn();
		led->loadCalibParamFromProfile();
		if (!wasOn) {
			led->turnLightOff();
		}
	}
}

bool wso_system::Calibration::applySystemCalibration(void)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* calib = SystemCaliber::getInstance(); calib) {
			auto* profile = board->getHbsDataProfile();
			calib->setupBoardProfile(profile);
		}

		if (auto* calib = SystemCaliber::getInstance(); calib) {
			ChainSetup::updateSpectrometerParameters();
			ChainSetup::updateDispersionParameters();
			ChainSetup::updateScanAxialResolutions();

			/*
			auto offsetX = calib->galvanometerOffsetX();
			auto offsetY = calib->galvanometerOffsetY();
			auto scaleX = calib->galvanometerScaleX();
			auto scaleY = calib->galvanometerScaleY();
			if (auto* p = OctScanOptions::getInstance(); p) {
				for (int i = 0; i < 3; i++) {
					p->setCorneaPatternRangeOffset(i, offsetX, offsetY);
					p->setCorneaPatternRangeScale(i, scaleX, scaleY);
					p->setRetinaPatternRangeOffset(i, offsetX, offsetY);
					p->setRetinaPatternRangeScale(i, scaleX, scaleY);
				}
			}
			*/
			board->getLsoFocusMotor()->loadCalibParamFromProfile();
			board->getOctFocusMotor()->loadCalibParamFromProfile();
			board->getOctReferMotor()->loadCalibParamFromProfile();
			board->getOctPolarMotor()->loadCalibParamFromProfile();
			board->getRetMirrorMotor()->loadCalibParamFromProfile();
			board->getOctAntLensMotor()->loadCalibParamFromProfile();
			board->getLsoFilterMotor()->loadCalibParamFromProfile();

			loadLightCalibKeepingState(board->getCorneaIrLeftLed());
			loadLightCalibKeepingState(board->getCorneaIrRightLed());
			loadLightCalibKeepingState(board->getRetinaIrLed());
			loadLightCalibKeepingState(board->getLsoWhiteLed());
		}
		return true;
	}
	return false;
}

bool wso_system::Calibration::loadMotorSetupCalibration(bool fetch, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->loadCalibBlockMotorSets(fetch, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::loadOctParamsCalibration(bool fetch, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->loadCalibBlockOctParams(fetch, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::loadLedSourceCalibration(bool fetch, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->loadCalibBlockLedSource(fetch, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::loadOctGalvanoCalibration(bool fetch, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->loadCalibBlockOctGalvano(fetch, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::loadDeviceConfigCalibration(bool fetch, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->loadCalibBlockDeviceCfg(fetch, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::loadStepMotorsCalibration(bool fetch, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->loadCalibBlockStepMotors(fetch, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::loadLsoSlitCalibration(bool fetch, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			auto* block = const_cast<HbsCalibLsoSlit*>(profile->getHbsCalibLsoSlit());
			if (!HbsLsoSlitUtil::isBlockSupported(profile)) {
				WsoLogWarn("LSO slit calibration block not supported by firmware, defaults in use.");
			}
			else if (!profile->loadCalibBlockLsoSlit(fetch, region)) {
				WsoLogWarn("Failed to load LSO slit calibration block, defaults in use.");
			}
			else if (!HbsLsoSlitUtil::isBlockValid(*block)) {
				WsoLogWarn("LSO slit calibration block empty or invalid, defaults in use.");
			}
			else {
				return true;
			}
			HbsLsoSlitUtil::resetBlock(*block);
		}
	}
	return false;
}

bool wso_system::Calibration::loadFactorySetup2Calibration(bool fetch, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->loadCalibBlockFactorySet2(fetch, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::saveMotorSetupCalibration(bool write, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->saveCalibBlockMotorSets(write, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::saveOctParamsCalibration(bool write, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->saveCalibBlockOctParams(write, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::saveLedSourceCalibration(bool write, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->saveCalibBlockLedSource(write, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::saveOctGalvanoCalibration(bool write, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->saveCalibBlockOctGalvano(write, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::saveDeviceConfigCalibration(bool write, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->saveCalibBlockDeviceCfg(write, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::saveStepMotorsCalibration(bool write, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->saveCalibBlockStepMotors(write, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::saveLsoSlitCalibration(bool write, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!HbsLsoSlitUtil::isBlockSupported(profile)) {
				return false;
			}
			if (!profile->saveCalibBlockLsoSlit(write, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::saveFactorySetup2Calibration(bool write, int region)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (!profile->saveCalibBlockFactorySet2(write, region)) {
				return false;
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::obtainSystemCalibration(SystemCalibration* sys_calib, bool fetch)
{
	if (!loadSystemCalibration(fetch)) {
		return false;
	}

	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (auto* param = profile->getHbsCalibMotorSets(); param) {
				HbsDataUtil::toDomain(*param, sys_calib->motorParam);
			}

			if (auto* param = profile->getHbsCalibOctParams(); param) {
				HbsDataUtil::toDomain(*param, sys_calib->dispersionRetina, sys_calib->dispersionCornea, sys_calib->spectrometer);
			}

			if (auto* param = profile->getHbsCalibOctGalvano(); param) {
				HbsDataUtil::toDomain(*param, sys_calib->octGalvano);
			}

			if (auto* param = profile->getHbsCalibLedSource(); param) {
				HbsDataUtil::toDomain(*param, sys_calib->sldParam, sys_calib->ledParam);
			}

			if (auto* param = profile->getHbsCalibLsoSlit(); param) {
				HbsLsoSlitUtil::toDomain(*param, sys_calib->lsoSlit);
			}
			return true;
		}
	}
	return false;
}

bool wso_system::Calibration::submitSystemCalibration(const SystemCalibration* sys_calib, bool write)
{
	if (auto* board = Hardware::getInstance()->getMainBoard(); board) {
		if (auto* profile = board->getHbsDataProfile(); profile) {
			if (auto* param = const_cast<HbsCalibMotorSets*>(profile->getHbsCalibMotorSets()); param) {
				HbsDataUtil::fromDomain(sys_calib->motorParam, *param);
			}

			if (auto* param = const_cast<HbsCalibOctParams*>(profile->getHbsCalibOctParams()); param) {
				HbsDataUtil::fromDomain(sys_calib->dispersionRetina, sys_calib->dispersionCornea, sys_calib->spectrometer, *param);
			}

			if (auto* param = const_cast<HbsCalibOctGalvano*>(profile->getHbsCalibOctGalvano()); param) {
				HbsDataUtil::fromDomain(sys_calib->octGalvano, *param);
			}

			if (auto* param = const_cast<HbsCalibLedSource*>(profile->getHbsCalibLedSource()); param) {
				HbsDataUtil::fromDomain(sys_calib->sldParam, sys_calib->ledParam, *param);
			}

			if (auto* param = const_cast<HbsCalibLsoSlit*>(profile->getHbsCalibLsoSlit()); param) {
				HbsLsoSlitUtil::fromDomain(sys_calib->lsoSlit, *param);
			}
		}
	}

	if (!saveSystemCalibration(write)) {
		return false;
	}

	applySystemCalibration();
	return true;
}


Calibration::CalibrationImpl& wso_system::Calibration::impl(void) const
{
	return *d_ptr;
}