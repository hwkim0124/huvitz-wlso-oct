#pragma once

#include <cstdint>
#include <sstream>
#include <string>


namespace semt_retina
{
	// B-scan image reference handed to the segmenter (from HCT-9000 OctGlobal); the pixel data is not owned.
	struct OctScanImage
	{
	public:
		const std::uint8_t* _data = nullptr;
		int _width = 0;
		int _height = 0;
		float _quality = 0.0f;
		float _sigRatio = 0.0f;
		int _refPoint = 0;
		bool _reversed = false;
		int _index = 0;
		float _rangeX = 6.0f;

	public:
		OctScanImage() {
			init();
		}

		OctScanImage(const std::uint8_t* data, int width, int height, float quality = 0.0f, float sigRatio = 0.0f, int refPoint = 0) {
			setup(data, width, height, quality, sigRatio, refPoint);
		}

		void init(void) {
			_data = nullptr;
			_width = 0;
			_height = 0;
			_quality = 0.0f;
			_sigRatio = 0.0f;
			_refPoint = 0;
			_reversed = false;
			_index = 0;
			return;
		}

		void setup(const std::uint8_t* data, int width, int height, float quality=0.0f, float sigRatio=0.0f, int refPoint=0) {
			_data = data;
			_width = width;
			_height = height;
			_quality = quality;
			_sigRatio = sigRatio;
			_refPoint = refPoint;
			return;
		}

		const std::uint8_t* getData(void) const {
			return _data;
		}

		int getWidth(void) const {
			return _width;
		}

		int getHeight(void) const {
			return _height;
		}

		void setReversed(bool flag) {
			_reversed = flag;
			return;
		}

		void setIndex(int index) {
			_index = index;
		}

		int getIndex(void) const {
			return _index;
		}

		bool isEmpty(void) const {
			return _data == nullptr || _width <= 0 || _height <= 0;
		}

		bool isReversed(void) const {
			return _reversed;
		}

		void setSize(int width, int height) {
			_width = width;
			_height = height;
			return;
		}

		void setRangeX(float range) {
			_rangeX = range;
		}

		float getRangeX() {
			return _rangeX;
		}

		float getQuality(void) const {
			return _quality;
		}

		float getSignalRatio(void) const {
			return _sigRatio;
		}

		int getReferencePoint(void) const {
			return _refPoint;
		}

		std::string text(bool type = true) {
			std::ostringstream ss;
			ss << (type ? "<ScanImage> " : "");
			ss << "width: " << this->_width << ", height: " << this->_height;
			ss << ", quality: " << this->_quality << ", sigRatio: " << this->_sigRatio;
			ss << ", refPoint: " << this->_refPoint;
			return ss.str();
		}
	};
}
