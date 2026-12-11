#pragma once

#include "OctReport.h"
#include "WidefieldScanReport.h"

namespace oct_angio {
	class AngioEtdrsChart;
	class AngioGridChart;
	class AngioDonutChart;
}

namespace oct_report
{
	// Report of a widefield (fundus) angio scan: the widefield report with the angiogram added.
	class OCTREPORT_DLL_API WidefieldAngioReport : public WidefieldScanReport
	{
	public:
		WidefieldAngioReport();
		virtual ~WidefieldAngioReport();

		WidefieldAngioReport(WidefieldAngioReport&& rhs);
		WidefieldAngioReport& operator=(WidefieldAngioReport&& rhs);
		WidefieldAngioReport(const WidefieldAngioReport& rhs) = delete;
		WidefieldAngioReport& operator=(const WidefieldAngioReport& rhs) = delete;

	public:
		bool updateContents(void) override;
		void clearContents(void) override;

		bool getAngioImageDescript(OctLayerStratumParam param, OctAngioImageDescript& desc) override;
		bool getAngioChartDescript(OctLayerStratumParam param, OctAngioChartDescript& desc) override;

		bool composeAngioImage(OctLayerStratumParam param) const;
		bool composeAngioETDRSChart(OctLayerStratumParam param, oct_angio::AngioEtdrsChart& chart) const;

	private:
		struct WidefieldAngioReportImpl;
		std::unique_ptr<WidefieldAngioReportImpl> d_ptr;
		WidefieldAngioReportImpl& impl(void) const;
	};
}
