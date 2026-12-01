#pragma once
#include <cstdint>

namespace wso_device::detail
{
	struct TriggeredPreviewFrame {
		uint8_t* bits;
		int32_t width, height, flip, format, bpp;
	};

	struct TriggeredPreviewTap {
		uint64_t (*generation)() = nullptr;
		void (*publish)(uint64_t, const TriggeredPreviewFrame&) = nullptr;
	};

	// State belongs to one triggered worker, not to the generic callback registry.
	struct TriggeredPreviewPump
	{
		TriggeredPreviewTap tap;
		// Constructed before BeginAcquisition, before this stream can queue its first image.
		uint64_t emptyQueueGeneration = tap.generation ? tap.generation() : 0;

		template<class SdkException, auto TimeoutError, class Camera, class Image, class Copy, class Dispatch>
		void next(const Camera& camera, Image& image, unsigned timeoutMs, Copy copy, Dispatch dispatch)
		{
			const auto generation = tap.generation ? tap.generation() : 0;
			// After a context boundary, an immediate pull can still return OLD SDK-ready
			// pixels. Forward them normally until an empty queue is observed in this epoch.
			const bool draining = generation != emptyQueueGeneration;
			try {
				image = camera->GetNextImage(draining ? 0 : timeoutMs);
			}
			catch (const SdkException& e) {
				if (draining && e.GetError() == TimeoutError) emptyQueueGeneration = generation;
				return;
			}
			try {
				auto frame = copy();
				if (!draining && tap.publish) tap.publish(generation, frame);
				dispatch(frame);
			}
			catch (...) {
				image->Release();
				throw;
			}
			image->Release();
		}
	};
}
