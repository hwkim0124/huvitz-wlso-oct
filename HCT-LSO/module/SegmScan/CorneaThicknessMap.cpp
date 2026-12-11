#include "pch.h"
#include "CorneaThicknessMap.h"
#include "SegmScan2.h"

using namespace segm_scan;


struct CorneaThicknessMap::CorneaThicknessMapImpl
{
	CorneaThicknessMapImpl()
	{
	}
};



CorneaThicknessMap::CorneaThicknessMap() :
	d_ptr(make_unique<CorneaThicknessMapImpl>())
{
}


segm_scan::CorneaThicknessMap::~CorneaThicknessMap() = default;
segm_scan::CorneaThicknessMap::CorneaThicknessMap(CorneaThicknessMap && rhs) = default;
CorneaThicknessMap & segm_scan::CorneaThicknessMap::operator=(CorneaThicknessMap && rhs) = default;


segm_scan::CorneaThicknessMap::CorneaThicknessMap(const CorneaThicknessMap & rhs)
	: d_ptr(make_unique<CorneaThicknessMapImpl>(*rhs.d_ptr))
{
}


CorneaThicknessMap & segm_scan::CorneaThicknessMap::operator=(const CorneaThicknessMap & rhs)
{
	*d_ptr = *rhs.d_ptr;
	return *this;
}


// HCT-9000 method for the EPI-BOW map. Tear film pools on the lower half, so where a lower
// point is thicker than its mirror point in the upper half, the smoothed excess is removed.
bool segm_scan::CorneaThicknessMap::applyTearFilmSubtraction(void)
{
	auto* tmap = getThicknessMap();
	if (!tmap || tmap->isEmpty()) {
		return false;
	}
	if (tmap->upperLayer() != OcularLayerType::EPI || tmap->lowerLayer() != OcularLayerType::BOW) {
		return false;
	}

	auto* image = tmap->getDataImage();
	if (!image) {
		return false;
	}
	auto w = image->getWidth();
	auto h = image->getHeight();

	auto thicks = image->copyDataInFloats();
	if (thicks.empty() || thicks.size() != (size_t)w * (size_t)h) {
		return false;
	}

	const float TEAR_FILM_MIN = 30.0f;
	const float TEAR_DIFF_MIN = 0.0f;
	const float TEAR_BLUR_SIZE = 11.0f;

	auto diffs = vector<float>(thicks.size(), 0.0f);
	for (int y = 0; y < h / 2; y++) {
		for (int x = 0; x < w; x++) {
			int idx1 = y * w + x;
			int idx2 = (h - 1 - y) * w + x;
			auto val1 = thicks[idx1];
			auto val2 = thicks[idx2];
			auto tear = val2 - val1;
			if (val1 > TEAR_FILM_MIN && val2 > TEAR_FILM_MIN && tear > TEAR_DIFF_MIN) {
				diffs[idx2] = tear;
			}
		}
	}

	CvImage tears;
	tears.fromFloat32((const unsigned char*)diffs.data(), w, h);
	tears.applyGaussianBlur(TEAR_BLUR_SIZE);

	auto ratio = tears.copyDataInFloats();
	if (ratio.size() != thicks.size()) {
		return false;
	}

	auto thick2 = thicks;
	for (int y = h / 2; y < h; y++) {
		for (int x = 0; x < w; x++) {
			int idx = y * w + x;
			auto tval = thicks[idx] - ratio[idx];
			if (tval > 0.0f) {
				thick2[idx] = tval;
			}
		}
	}

	image->fromFloat32((const unsigned char*)thick2.data(), w, h);
	return true;
}


CorneaThicknessMap::CorneaThicknessMapImpl & segm_scan::CorneaThicknessMap::getImpl(void) const
{
	return *d_ptr;
}
