#pragma once
#include <cstdint>

namespace wso_system
{
	enum class Cam3IrSnapshotResult : int32_t {
		Ok = 0, NoSnapshot = 1, NoPreviewFrame = 2, UnsupportedPixelFormat = 3,
		BufferTooSmall = 4, InvalidArgument = 5, InternalError = 6, RuntimeUnavailable = 7
	};
}
