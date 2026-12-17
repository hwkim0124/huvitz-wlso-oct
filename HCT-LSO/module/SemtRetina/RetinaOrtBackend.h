#pragma once

#include "SemtRetina.h"


namespace semt_retina
{
	// Retina layer network on ONNX Runtime with the CUDA execution provider.
	// RetinaSegmentModel tries it first and stays on the OpenVINO runtime when it does not load.
	class RetinaOrtBackend
	{
	public:
		// One per process, never destroyed (see RetinaOrtBackend.cpp).
		static RetinaOrtBackend& instance(void);

		RetinaOrtBackend(const RetinaOrtBackend& rhs) = delete;
		RetinaOrtBackend& operator=(const RetinaOrtBackend& rhs) = delete;

	public:
		// Loads both models on the first call. False when ONNX Runtime, its CUDA provider,
		// a usable GPU or a model file is missing.
		bool load(void);

		// bscan: width x height, 8 bit. probs: classes x height x width, planar,
		// the layout retina_layer_model.dll returns.
		bool infer(const unsigned char* bscan, int width, int height, float* probs);

	private:
		RetinaOrtBackend();
		~RetinaOrtBackend();

		struct RetinaOrtBackendImpl;
		std::unique_ptr<RetinaOrtBackendImpl> d_ptr;
		RetinaOrtBackendImpl& impl(void) const;
	};
}
