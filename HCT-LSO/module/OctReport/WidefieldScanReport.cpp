#include "pch.h"
#include "WidefieldScanReport.h"
#include "OpticDiscScanReport.h"
#include "ProtocolSource.h"
#include "OctReport2.h"

using namespace oct_report;


struct WidefieldScanReport::WidefieldScanReportImpl
{
	OpticDiscScanReport disc;

	WidefieldScanReportImpl()
	{
	}
};


oct_report::WidefieldScanReport::WidefieldScanReport() :
	d_ptr(std::make_unique<WidefieldScanReportImpl>())
{
}


oct_report::WidefieldScanReport::~WidefieldScanReport() = default;
oct_report::WidefieldScanReport::WidefieldScanReport(WidefieldScanReport&& rhs) = default;
WidefieldScanReport& oct_report::WidefieldScanReport::operator=(WidefieldScanReport&& rhs) = default;


bool oct_report::WidefieldScanReport::updateContents(void)
{
	// Clears both parts, then locates the fovea.
	bool result = MacularScanReport::updateContents();

	// The disc part reads the B-scans as a stack of parallel lines, so it is measured on a cube
	// or an angio scan only.
	bool isEnface = !isSourceEmpty() && getScanPattern()->isEnfacePattern();
	impl().disc.setProtocolSource(isEnface ? getProtocolSource() : nullptr, isEnface);
	return result;
}

void oct_report::WidefieldScanReport::clearContents(void)
{
	MacularScanReport::clearContents();
	impl().disc.clearContents();
	return;
}

bool oct_report::WidefieldScanReport::getClockChartDescript(OctLayerStratumParam param, OctClockChartDescript& desc)
{
	if (impl().disc.isSourceEmpty()) {
		return false;
	}
	return impl().disc.getClockChartDescript(param, desc);
}

bool oct_report::WidefieldScanReport::getOpticDiscSummaryDescript(OctOpticDiscSummaryDescript& desc)
{
	return impl().disc.getOpticDiscSummaryDescript(desc);
}


WidefieldScanReport::WidefieldScanReportImpl& oct_report::WidefieldScanReport::impl(void) const
{
	return *d_ptr;
}
