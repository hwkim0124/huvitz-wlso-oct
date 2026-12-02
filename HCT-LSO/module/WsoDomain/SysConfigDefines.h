#pragma once
#include "WsoDomain2.h"

#include <functional>
#include <string>

namespace wso_domain
{
	const int OCT_GALVANO_SCALE_NUM = 8;
	const float OCT_GALVANO_SCALE_MAX = 5.0f;
	const float OCT_GALVANO_SCALE_MIN = 0.1f;

	struct CorneaCameraConfigParam {
		float again_left = 0.0f;
		float again_right = 0.0f;
		float again_lower = 0.0f;
		float dgain_left = 0.0f;
		float dgain_right = 0.0f;
		float dgain_lower = 0.0f;
		float exposTime_left = 0.0f;
		float exposTime_right = 0.0f;
		float exposTime_lower = 0.0f;
		// Shift of each camera's frame image inside the preview display, in frame pixels
		// (+x right, +y down). Display only: the frames themselves are delivered unshifted.
		int shiftX_left = 0;
		int shiftY_left = 0;
		int shiftX_right = 0;
		int shiftY_right = 0;
		int shiftX_lower = 0;
		int shiftY_lower = 0;
	};
	// Mirrored by WsoNativeLib/WsoConfig.cs; the C# side checks Marshal.SizeOf at run time
	// (getCorneaCameraConfigStructSize). Update both when the layout changes.
	static_assert(sizeof(CorneaCameraConfigParam) == 15 * 4, "CorneaCameraConfigParam layout changed; update the C# mirror");

	struct RetinaCameraConfigParam {
		float again = 0.0f;
		float dgain = 0.0f;
		float exposTime = 0.0f;
	};

	struct LcdFixationParam {
		int row = 0;
		int col = 0;
		int bright = 0;
		int blink = 0;
		int period = 0;
		int ontime = 0;
		int fixtype = 0;
	};

}