#pragma once

#include "OctReport.h"
#include "MacularScanReport.h"


namespace oct_report
{
	// Report of a widefield (fundus) scan, which holds both the fovea and the optic disc.
	// The fovea part is the macular report itself; the disc part is an optic disc report
	// kept on the same source.
	class OCTREPORT_DLL_API WidefieldScanReport : public MacularScanReport
	{
	public:
		WidefieldScanReport();
		virtual ~WidefieldScanReport();

		WidefieldScanReport(WidefieldScanReport&& rhs);
		WidefieldScanReport& operator=(WidefieldScanReport&& rhs);
		WidefieldScanReport(const WidefieldScanReport& rhs) = delete;
		WidefieldScanReport& operator=(const WidefieldScanReport& rhs) = delete;

	public:
		bool updateContents(void) override;
		void clearContents(void) override;

		bool getClockChartDescript(OctLayerStratumParam param, OctClockChartDescript& desc) override;
		bool getOpticDiscSummaryDescript(OctOpticDiscSummaryDescript& desc) override;

	private:
		struct WidefieldScanReportImpl;
		std::unique_ptr<WidefieldScanReportImpl> d_ptr;
		WidefieldScanReportImpl& impl(void) const;
	};
}

