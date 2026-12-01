#include "Cam3IrPreview.h"
#include "Cam3IrSnapshot.h"
#include "DeviceCameras.h"
#include "DeviceDefines.h"

namespace wso_system::ir
{
	wso_device::detail::TriggeredPreviewTap beginPreview(const wso_domain::LsoFundusPreviewRequest& request)
	{
		// Board mode 1 is IR. ICG shares its lamp but is not an IR preview.
		if (request.fundusMode != 1 || request.previewLight != static_cast<int>(wso_domain::LightType::RETINA_IR_LED))
			return {};
		snapshots().beginPreview();
		return {
			[] { return snapshots().generation(); },
			[](uint64_t generation, const wso_device::detail::TriggeredPreviewFrame& frame) {
				snapshots().publish(generation, {frame.bits, frame.width, frame.height, frame.format,
					frame.bpp, wso_domain::FUNDUS_FILR_FRAME_BUFFER_SIZE});
			}
		};
	}
}
