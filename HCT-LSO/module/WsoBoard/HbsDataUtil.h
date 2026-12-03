#pragma once

#include "WsoBoard.h"
#include "HbsDefines.h"

namespace wso_board
{
	class WSOBOARD_DLL_API HbsDataUtil
	{
	public:
		static unsigned int getCalibBlockDataSize(int blockIdx);

		// Calibration blocks <-> domain structs (BoardDefines.h). Block 6 is in HbsLsoSlitUtil.
		static void toDomain(const HbsCalibMotorSets& src, MotorCalibration& dst);
		static void fromDomain(const MotorCalibration& src, HbsCalibMotorSets& dst);

		static void toDomain(const HbsCalibOctParams& src, DispersionCalibration& retina, DispersionCalibration& cornea, SpectrometerCalibration& spectrometer);
		static void fromDomain(const DispersionCalibration& retina, const DispersionCalibration& cornea, const SpectrometerCalibration& spectrometer, HbsCalibOctParams& dst);

		static void toDomain(const HbsCalibOctGalvano& src, OctGalvanometerCalibration& dst);
		static void fromDomain(const OctGalvanometerCalibration& src, HbsCalibOctGalvano& dst);

		static void toDomain(const HbsCalibLedSource& src, SldCalibration& sld, LedCalibration& led);
		static void fromDomain(const SldCalibration& sld, const LedCalibration& led, HbsCalibLedSource& dst);
	};
}