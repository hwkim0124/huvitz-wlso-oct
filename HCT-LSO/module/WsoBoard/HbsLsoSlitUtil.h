#pragma once

#include "WsoBoard.h"
#include "HbsDefines.h"

namespace wso_board
{
	class HbsDataProfile;

	// LSO slit calibration block (block 6): checks and mapping to the domain struct.
	class WSOBOARD_DLL_API HbsLsoSlitUtil
	{
	public:
		// True when the firmware exposes block 6 with the size this host was built for.
		// The block must not be read or written otherwise.
		static bool isBlockSupported(const HbsDataProfile* profile);

		// False for an erased or never-programmed block (0xFFFF / 0xFF or zeros).
		static bool isBlockValid(const HbsCalibLsoSlit& block);

		// Empty block: no profile valid, every mode slot unassigned.
		static void resetBlock(HbsCalibLsoSlit& block);

		static void toDomain(const HbsCalibLsoSlit& src, LsoSlitCalibration& dst);

		// crc is left to the write path; reserved bytes keep what the block already holds.
		static void fromDomain(const LsoSlitCalibration& src, HbsCalibLsoSlit& dst);
	};
}
