#pragma once

#include "WsoSystem2.h"

namespace wso_system
{
	extern "C"
	{
		bool WSOSYSTEM_DLL_API __stdcall fetchSystemCalibration(SystemCalibration* sys_calib, bool reload);
		bool WSOSYSTEM_DLL_API __stdcall applySystemCalibration(const SystemCalibration* sys_calib, bool write);

		// sizeof(SystemCalibration), checked by the C# mirror before the struct crosses the boundary.
		int WSOSYSTEM_DLL_API __stdcall getSystemCalibrationStructSize(void);
	}
}