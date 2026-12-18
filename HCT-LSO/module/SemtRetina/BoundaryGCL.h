#pragma once

#include "SemtRetina.h"
#include "RetinaBoundary.h"


namespace semt_retina
{
	class RetinaSegmenter;
	class RetinaBoundary;

	// Not searched in the image: the midpoint of the NFL and IPL boundaries.
	class SEMTRETINA_DLL_API BoundaryGCL : public RetinaBoundary
	{
	public:
		BoundaryGCL(RetinaSegmenter* segm);
		virtual ~BoundaryGCL();

		BoundaryGCL(BoundaryGCL&& rhs);
		BoundaryGCL& operator=(BoundaryGCL&& rhs);
		BoundaryGCL(const BoundaryGCL& rhs) = delete;
		BoundaryGCL& operator=(const BoundaryGCL& rhs) = delete;

	public:
		bool detectBoundary(void);
		bool reconstructLayer(void);

	private:
		struct BoundaryGCLImpl;
		std::unique_ptr<BoundaryGCLImpl> d_ptr;
		BoundaryGCLImpl& impl(void) const;
	};
}

