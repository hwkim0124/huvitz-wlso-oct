#pragma once

#include "OctPattern2.h"
#include "PatternScan.h"

#include <memory>


namespace oct_pattern
{
	class OCTPATTERN_DLL_API PreviewScan : public PatternScan
	{
	public:
		PreviewScan();
		virtual ~PreviewScan();

		PreviewScan(PreviewScan&& rhs);
		PreviewScan& operator=(PreviewScan&& rhs);
		PreviewScan(const PreviewScan& rhs);
		PreviewScan& operator=(const PreviewScan& rhs);

	public:
		virtual bool buildPattern(bool hidden = false);

		// Times each HD line is scanned at capture, taken by the next buildPattern(). The
		// frames of a line are averaged into the preview image of the result, so one repeat
		// captures a single frame without averaging.
		void setNumberOfRepeatsHD(int repeats);
		int getNumberOfRepeatsHD(void) const;

	protected:
		void buildPatternPoint(void) override;
		void buildPatternLine(bool isVert) override;
		void buildPatternCircle(void) override;
		void buildPatternCross(void) override;
		void buildPatternRadial(void) override;
		void buildPatternRaster(bool isVert) override;
		void buildPatternCube(bool isVert) override;

		void buildPreviewPoint(void);
		void buildPreviewHidden(void);
		void buildPreviewLine(bool isVert, int lineCount = 0);
		void buildPreviewCircle(void);
		void buildPreviewCross(void);
		void buildPreviewRadial(void);
		void buildPreviewRaster(bool isVert);
		void buildPreviewCube(bool isVert);
		void buildPreviewMultiLine(bool isVert);

	private:
		struct PreviewScanImpl;
		std::unique_ptr<PreviewScanImpl> d_ptr;
		PreviewScanImpl& getImpl(void) const;
	};
}
