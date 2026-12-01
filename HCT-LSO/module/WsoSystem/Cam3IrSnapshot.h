#pragma once
#include <atomic>
#include "Cam3IrSnapshotResult.h"
#include <memory>
#include <mutex>
#include <vector>

namespace wso_system
{
	namespace ir
	{
		struct Source {
			const uint8_t* pixels;
			int32_t width, height, format, bytesPerPixel;
			size_t capacity;
		};

		class Store {
			struct Frame {
				std::vector<uint8_t> pixels;
				uint32_t width, height;
			};
			std::mutex mutex_;
			std::atomic<uint64_t> generation_{1};
			enum class Preview { Closed, Starting, Running };
			Preview preview_ = Preview::Closed;
			std::shared_ptr<Frame> live_;
			Cam3IrSnapshotResult liveResult_ = Cam3IrSnapshotResult::NoPreviewFrame;
			std::shared_ptr<const Frame> frozen_;
			Cam3IrSnapshotResult frozenResult_ = Cam3IrSnapshotResult::NoSnapshot;
			uint64_t sequence_ = 0, attempt_ = 0;
			void discardLive();
		public:
			void beginPreview();
			void admitPreview();
			void closePreview();
			void invalidate();
			void shutdown();
			uint64_t generation() const { return generation_.load(); }
			void publish(uint64_t generation, const Source& src);
			Cam3IrSnapshotResult freeze(uint64_t* id);
			Cam3IrSnapshotResult get(uint64_t id, uint8_t* dst, uint32_t capacity, uint32_t* side, uint32_t* bytes);
			Cam3IrSnapshotResult clear(uint64_t expected);
		};
		Store& snapshots();
	}
}
