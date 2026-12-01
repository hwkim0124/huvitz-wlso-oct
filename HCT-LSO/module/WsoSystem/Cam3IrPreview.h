#pragma once
#include "LsoCameraStruct.h"
#include "TriggeredPreviewPump.h"

namespace wso_system::ir
{
	wso_device::detail::TriggeredPreviewTap beginPreview(const wso_domain::LsoFundusPreviewRequest& request);
	void forgetReleasedPreview();
}
