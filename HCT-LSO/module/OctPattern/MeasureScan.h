#pragma once

#include "OctPattern2.h"
#include "PatternScan.h"

#include <memory>


namespace oct_pattern
{
	class OCTPATTERN_DLL_API MeasureScan : public PatternScan
	{
	public:
		MeasureScan();
		virtual ~MeasureScan();

		MeasureScan(MeasureScan&& rhs);
		MeasureScan& operator=(MeasureScan&& rhs);
		MeasureScan(const MeasureScan& rhs);
		MeasureScan& operator=(const MeasureScan& rhs);

	public:
		virtual bool buildPattern(bool hidden=false);

	protected:
		void buildPatternPoint(void) override;
		void buildPatternLine(bool isVert) override;
		void buildPatternCircle(void) override;
		void buildPatternCross(void) override;
		void buildPatternRadial(void) override;
		void buildPatternRaster(bool isVert) override;
		void buildPatternCube(bool isVert) override;

	private:
		struct MeasureScanImpl;
		std::unique_ptr<MeasureScanImpl> d_ptr;
		MeasureScanImpl& getImpl(void) const;
	};
}
