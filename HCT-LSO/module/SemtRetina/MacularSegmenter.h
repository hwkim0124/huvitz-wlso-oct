#pragma once

#include "SemtRetina.h"
#include "RetinaSegmenter.h"

namespace semt_retina
{
	class SEMTRETINA_DLL_API MacularSegmenter : public RetinaSegmenter
	{
	public:
		MacularSegmenter(RetinaSegmFrame* frame);
		virtual ~MacularSegmenter();

		MacularSegmenter(MacularSegmenter&& rhs);
		MacularSegmenter& operator=(MacularSegmenter&& rhs);
		MacularSegmenter(const MacularSegmenter& rhs) = delete;
		MacularSegmenter& operator=(const MacularSegmenter& rhs) = delete;

	public:
		bool segment(bool angio) override;

	protected:
		void resetAlgorithms(void) override;

	private:
		struct MacularSegmenterImpl;
		std::unique_ptr<MacularSegmenterImpl> d_ptr;
		MacularSegmenterImpl& impl(void) const;
	};
}

