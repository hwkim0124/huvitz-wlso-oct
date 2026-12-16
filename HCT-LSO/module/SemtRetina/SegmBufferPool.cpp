#include "pch.h"
#include "SegmBufferPool.h"

#include <unordered_map>

using namespace semt_retina;
using namespace std;


namespace
{
	// What one thread may keep; beyond it buffers go back to the OS.
	constexpr size_t MAX_POOLED_BYTES = 256u * 1024 * 1024;

	// Free buffers of one thread, by exact size. Only that thread touches it, so there is no lock.
	struct BufferCache
	{
		unordered_map<size_t, vector<void*>> freeBuffers;
		size_t pooledBytes = 0;

		~BufferCache()
		{
			for (auto& entry : freeBuffers) {
				for (auto* buffer : entry.second) {
					cv::fastFree(buffer);
				}
			}
		}

		void* take(size_t bytes)
		{
			auto found = freeBuffers.find(bytes);
			if (found == freeBuffers.end() || found->second.empty()) {
				return nullptr;
			}
			auto* buffer = found->second.back();
			found->second.pop_back();
			pooledBytes -= bytes;
			return buffer;
		}

		bool give(void* buffer, size_t bytes) noexcept
		{
			if (pooledBytes + bytes > MAX_POOLED_BYTES) {
				return false;
			}
			try {
				freeBuffers[bytes].push_back(buffer);
			}
			catch (const bad_alloc&) {
				return false;
			}
			pooledBytes += bytes;
			return true;
		}
	};

	thread_local BufferCache* t_cache = nullptr;	// this thread's pool, if it has one
	thread_local int t_useDepth = 0;				// above zero while a B-scan is being segmented


	// Stands in front of OpenCV's default allocator. Large cv::Mat buffers come from the thread's pool
	// while a B-scan is being segmented; every other request goes to the allocator that was there before.
	class PooledMatAllocator : public cv::MatAllocator
	{
	public:
		explicit PooledMatAllocator(cv::MatAllocator* prev) : previous(prev)
		{
		}

		cv::UMatData* allocate(int dims, const int* sizes, int type, void* data0, size_t* step,
			cv::AccessFlag flags, cv::UMatUsageFlags usageFlags) const override
		{
			if (data0 == nullptr && t_useDepth > 0) {
				size_t total = CV_ELEM_SIZE(type);
				for (int i = dims - 1; i >= 0; i--) {
					total *= sizes[i];
				}
				if (total >= SegmBufferPool::MIN_BUFFER_BYTES) {
					// Row steps as OpenCV's own allocator sets them.
					size_t bytes = CV_ELEM_SIZE(type);
					for (int i = dims - 1; i >= 0; i--) {
						if (step != nullptr) {
							step[i] = bytes;
						}
						bytes *= sizes[i];
					}
					auto data = make_unique<cv::UMatData>(this);
					data->data = data->origdata = static_cast<uchar*>(SegmBufferPool::acquire(total));
					data->size = total;
					return data.release();
				}
			}
			return previous->allocate(dims, sizes, type, data0, step, flags, usageFlags);
		}

		bool allocate(cv::UMatData* data, cv::AccessFlag, cv::UMatUsageFlags) const override
		{
			return data != nullptr;
		}

		// OpenCV sends a buffer back to the allocator that made it, so only pooled ones arrive here.
		void deallocate(cv::UMatData* data) const override
		{
			if (data == nullptr) {
				return;
			}
			unique_ptr<cv::UMatData> owner(data);
			SegmBufferPool::release(data->origdata, data->size);
			data->origdata = nullptr;
		}

		cv::MatAllocator* const previous;
	};

	// Installed on the first segmentation and taken out again when this module unloads.
	struct MatAllocatorHook
	{
		PooledMatAllocator allocator;

		MatAllocatorHook() : allocator(cv::Mat::getDefaultAllocator())
		{
			cv::Mat::setDefaultAllocator(&allocator);
		}

		~MatAllocatorHook()
		{
			if (cv::Mat::getDefaultAllocator() == &allocator) {
				cv::Mat::setDefaultAllocator(allocator.previous);
			}
		}
	};

	void installMatAllocator(void)
	{
		static MatAllocatorHook hook;
	}
}


struct SegmBufferPool::SegmBufferPoolImpl
{
	BufferCache cache;
	bool attached = false;

	SegmBufferPoolImpl()
	{
	}
};


SegmBufferPool::SegmBufferPool() :
	d_ptr(make_unique<SegmBufferPoolImpl>())
{
	// A pool created while the thread already has one leaves that one in charge.
	if (t_cache == nullptr) {
		t_cache = &d_ptr->cache;
		d_ptr->attached = true;
	}
}


semt_retina::SegmBufferPool::~SegmBufferPool()
{
	if (d_ptr->attached && t_cache == &d_ptr->cache) {
		t_cache = nullptr;
	}
}


void* semt_retina::SegmBufferPool::acquire(std::size_t bytes)
{
	if (bytes >= MIN_BUFFER_BYTES && t_useDepth > 0 && t_cache != nullptr) {
		if (auto* buffer = t_cache->take(bytes)) {
			return buffer;
		}
	}
	return cv::fastMalloc(bytes);
}


void semt_retina::SegmBufferPool::release(void* buffer, std::size_t bytes) noexcept
{
	if (buffer == nullptr) {
		return;
	}
	// Kept whenever the thread has a pool, so a frame freed after its segmentation still feeds the next one.
	if (bytes >= MIN_BUFFER_BYTES && t_cache != nullptr && t_cache->give(buffer, bytes)) {
		return;
	}
	cv::fastFree(buffer);
}


semt_retina::SegmBufferPool::Use::Use()
{
	installMatAllocator();
	if (t_cache == nullptr) {
		ownPool = make_unique<SegmBufferPool>();
	}
	t_useDepth++;
}


semt_retina::SegmBufferPool::Use::~Use()
{
	t_useDepth--;
}
