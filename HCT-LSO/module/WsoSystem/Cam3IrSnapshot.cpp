#include "Cam3IrSnapshot.h"
#include <algorithm>
#include <cstring>
#include <limits>

using namespace wso_system;
using namespace wso_system::ir;
using Result = Cam3IrSnapshotResult;

Store& wso_system::ir::snapshots()
{
	static Store store;
	return store;
}

void Store::discardLive()
{
	++generation_;
	live_.reset();
	liveResult_ = Result::NoPreviewFrame;
}

void Store::beginPreview()
{
	std::lock_guard lock(mutex_);
	discardLive();
	preview_ = Preview::Starting;
}

void Store::admitPreview()
{
	std::lock_guard lock(mutex_);
	if (preview_ == Preview::Starting) preview_ = Preview::Running;
}

void Store::closePreview()
{
	std::lock_guard lock(mutex_);
	preview_ = Preview::Closed;
	discardLive();
}

void Store::invalidate()
{
	std::lock_guard lock(mutex_);
	discardLive();
	frozen_.reset();
	attempt_ = 0;
}

void Store::shutdown()
{
	std::lock_guard lock(mutex_);
	preview_ = Preview::Closed;
	discardLive();
	frozen_.reset();
	attempt_ = 0;
}

void Store::publish(uint64_t generation, const Source& src)
{
	std::lock_guard lock(mutex_);
	if (generation != generation_ || preview_ == Preview::Closed) return;
	// Spinnaker IEnumerationT::GetValue() returns the SDK enum (Mono8 = 0).
	// PFNC describes the same wire format with the value 0x01080001.
	if ((src.format != 0 && src.format != 0x01080001) || src.bytesPerPixel != 1) {
		liveResult_ = Result::UnsupportedPixelFormat;
		return;
	}
	liveResult_ = Result::InternalError;
	if (!src.pixels || src.width <= 0 || src.height <= 0) return;
	const uint64_t raw = uint64_t(src.width) * src.height;
	const uint64_t side = (std::min)(src.width, src.height);
	if (raw > src.capacity || side * side > UINT32_MAX / 4) return;
	try {
		// Reuse the callback staging buffer unless an attempt or reader still owns it.
		if (live_.use_count() != 1) live_ = std::make_shared<Frame>();
		live_->pixels.resize(static_cast<size_t>(raw));
		std::memcpy(live_->pixels.data(), src.pixels, static_cast<size_t>(raw));
		live_->width = src.width;
		live_->height = src.height;
		liveResult_ = Result::Ok;
	}
	catch (const std::bad_alloc&) {}
}

Result Store::freeze(uint64_t* id)
{
	if (!id) return Result::InvalidArgument;
	std::lock_guard lock(mutex_);
	if (++sequence_ == 0) ++sequence_;
	*id = attempt_ = sequence_;
	frozenResult_ = preview_ == Preview::Running ? liveResult_ : Result::NoPreviewFrame;
	frozen_ = frozenResult_ == Result::Ok ? live_ : nullptr;
	return frozenResult_;
}

Result Store::clear(uint64_t expected)
{
	std::lock_guard lock(mutex_);
	if (expected && expected != attempt_) return Result::NoSnapshot;
	frozen_.reset();
	attempt_ = 0;
	return Result::Ok;
}

Result Store::get(uint64_t id, uint8_t* dst, uint32_t capacity, uint32_t* side, uint32_t* bytes)
{
	if (side) *side = 0;
	if (bytes) *bytes = 0;
	if (!side || !bytes || side == bytes || (!dst && capacity)) return Result::InvalidArgument;
	std::shared_ptr<const Frame> frame;
	{
		std::lock_guard lock(mutex_);
		if (!id || id != attempt_) return Result::NoSnapshot;
		if (frozenResult_ != Result::Ok) return frozenResult_;
		frame = frozen_;
	}
	const uint32_t d = (std::min)(frame->width, frame->height);
	*side = d;
	*bytes = 4u * d * d;
	if (capacity < *bytes) return Result::BufferTooSmall;
	const auto left = (frame->width - d) / 2, top = (frame->height - d) / 2;
	const int64_t radiusSquared = int64_t(d) * d;
	for (uint32_t y = 0; y < d; ++y) {
		const uint8_t* row = frame->pixels.data() + size_t(y + top) * frame->width + left;
		const int64_t dy = 2LL * y + 1 - d;
		for (uint32_t x = 0; x < d; ++x, dst += 4) {
			const int64_t dx = 2LL * x + 1 - d;
			const bool inside = dx * dx + dy * dy <= radiusSquared;
			dst[0] = dst[1] = dst[2] = inside ? row[x] : 0;
			dst[3] = inside ? 255 : 0;
		}
	}
	return Result::Ok;
}
