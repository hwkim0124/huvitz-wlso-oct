#include "pch.h"
#include "OpticDiscSession.h"
#include "SegmProc2.h"
#include "semt_retina.h"

using namespace segm_proc;


struct OpticDiscSession::OpticDiscSessionImpl
{
	cv::Mat enfaceBMO;
	vector<Point> discPoint;
	vector<Point> smoothContour;

	int enfaceHeight, enfaceWidth;

	OpticDiscSessionImpl() {

	}
};


// Direct initialization of static smart pointer.
std::unique_ptr<OpticDiscSession::OpticDiscSessionImpl> OpticDiscSession::d_ptr(new OpticDiscSessionImpl());


OpticDiscSession::OpticDiscSession()
{
}


OpticDiscSession::~OpticDiscSession()
{
}


bool segm_proc::OpticDiscSession::initialize(void)
{
	auto& desc = getScanDataSource()->getScanPattern();
	int overlaps = desc.getScanOverlaps();
	int n_patterns = getScanDataSource()->getPatternContentCount();
	int n_previews = getScanDataSource()->getPreviewContentCount();

	clearAllPatternBsegms();
	for (int i = 0; i < n_patterns; i++) {
		auto bscan = getScanDataSource()->getPatternContent(i);
		if (bscan == nullptr || bscan->isEmpty()) {
			LogD() << "Optic disc pattern bscan data is empty!, index: " << i;
			return false;
		}

		auto bsegm = make_unique<DiscBsegm>();
		// if (!(i % overlaps)) {
			bsegm->loadSource(bscan->getImageBuffer(), bscan->getImageWidth(), bscan->getImageHeight());
		// }
		bsegm->setPatternDescript(desc);
		addPatternBsegm(std::move(bsegm));
	}
	LogD() << "Optic disc session, pattern bscan data loaded, size: " << n_patterns;

	clearAllPreviewBsegms();
	for (int i = 0; i < n_previews; i++) {
		auto bscan = getScanDataSource()->getPreviewContent(i);
		if (bscan == nullptr || bscan->isEmpty()) {
			LogD() << "Optic disc preview bscan data is empty!, index: " << i;
			return false;
		}

		auto bsegm = make_unique<DiscBsegm>();
		bsegm->loadSource(bscan->getImageBuffer(), bscan->getImageWidth(), bscan->getImageHeight());
		bsegm->setPatternDescript(desc);
		addPreviewBsegm(std::move(bsegm));
	}

	LogD() << "Optic disc session, preview bscan data loaded, size: " << n_previews;

	// Loads the retina layer model once. If it is missing, segmentation stays on the classical path.
	semt_retina::RetinaSegmentModel::initializeNetwork();
	return true;
}


bool segm_proc::OpticDiscSession::rectify(void)
{
	// The disc margin is checked across neighbouring lines, and cleared when fewer than three
	// lines show it. A widefield line pattern cannot pass that, so each B-scan keeps its own.
	auto& desc = getScanDataSource()->getScanPattern();
	if (desc.isFundusScan() && !desc.isEnfacePattern()) {
		return true;
	}

	if (semt_retina::RetinaSegmentModel::isInitialized()) {
		delineateOpticDiscMargins();
	}
	else {
		determineDiscRange();
	}
	return true;
}


// Fits one closed contour through the disc margins the layer model found on each B-scan.
void segm_proc::OpticDiscSession::delineateOpticDiscMargins(void)
{
	if (!filterOpticDiscSet()) {
		return;
	}

	auto bsegm = getPatternBsegm(0);
	auto pattern = bsegm->getPatternDescript();

	auto width = pattern.getNumberOfScanPoints();
	auto height = pattern.getNumberOfScanPoints();
	auto bmos1 = vector<semt_retina::BmoPoint>();
	auto bmos2 = vector<semt_retina::BmoPoint>();
	auto input = vector<semt_retina::BmoPoint>();
	auto output = vector<semt_retina::BmoPoint>();
	auto indice = vector<int>();

	auto nscans = getPatternBsegmCount();
	for (int i = 0; i < nscans; i++) {
		auto bsegm = getPatternBsegm(i);
		if (bsegm != nullptr) {
			int x1, x2;
			semt_retina::BmoPoint disc1, disc2;

			if (bsegm->getOpticNerveDiscRange(x1, x2)) {
				disc1.x = ((float)x1 / pattern.getNumberOfScanPoints() * width);
				disc1.y = ((float)i / (pattern.getNumberOfScanLines() - 1) * height);
				disc2.x = ((float)x2 / pattern.getNumberOfScanPoints() * width);
				disc2.y = ((float)i / (pattern.getNumberOfScanLines() - 1) * height);

				if (pattern.isVerticalScan()) {
					std::swap(disc1.x, disc1.y);
					std::swap(disc2.x, disc2.y);
				}
				bmos1.push_back(disc1);
				bmos2.push_back(disc2);
				indice.push_back(i);
			}
		}
		else {
			return;
		}
	}

	int nline = (int)indice.size();
	for (int i = 0; i < nline; i++) {
		input.push_back(bmos1[i]);
	}
	for (int i = nline - 1; i >= 0; i--) {
		input.push_back(bmos2[i]);
	}

	if (semt_retina::BmoSmoother::smoothBmoPoints(input, output)) {
		if (pattern.isVerticalScan()) {
			for (size_t i = 0; i < output.size(); i++) {
				std::swap(output[i].x, output[i].y);
			}
		}
		for (int i = 0; i < nline; i++) {
			bmos1[i] = output[i];
		}
		for (int i = 0; i < nline; i++) {
			bmos2[i] = output[output.size() - i - 1];
		}

		double ratioX = (float)pattern.getNumberOfScanPoints() / width;
		double ratioY = (float)pattern.getNumberOfScanLines() / height;

		for (int i = 0; i < nline; i++) {
			auto index = indice[i];
			auto bsegm = getPatternBsegm(index);
			Point disc1, disc2;

			disc1.x = (int)(bmos1[i].x * ratioX + 0.5f);
			disc1.y = (int)(bmos1[i].y * ratioY + 0.5f);
			disc2.x = (int)(bmos2[i].x * ratioX + 0.5f);
			disc2.y = (int)(bmos2[i].y * ratioY + 0.5f);

			bsegm->setOpticNerveDiscRange(disc1.x, disc2.x);
			bsegm->elaborateParams(bsegm->getRetinaLayers()->getILM(), bsegm->getRetinaLayers()->getBRM());
		}
	}
	return;
}


void segm_proc::OpticDiscSession::determineDiscRange(void)
{
	if (filterOpticDiscSet()) {

	}

	auto bsegm = getPatternBsegm(0);
	auto pattern = bsegm->getPatternDescript();
	// if (pattern.isOpticDiscScan() && pattern.isCubePattern() && pattern.getScanRangeX() < 12.0f)
	{
		d_ptr->enfaceHeight = 512;
		d_ptr->enfaceWidth = 512;

		if (!makeBRMImage(pattern)) {
			return;
		}
		elaborateDiscRange(pattern);
	}
	return;
}

bool segm_proc::OpticDiscSession::makeBRMImage(OctScanPattern pattern) 
{
	auto lines = vector<vector<uint8_t>>();
	auto flags = vector<bool>();
	auto pixels = vector<uint8_t>();
	auto discVector = vector<Point>();


	bool output;
	int rows, cols;

	if (pattern.isHorizontalScan()) {
		rows = pattern.getNumberOfScanLines();
		cols = pattern.getNumberOfScanPoints();
	}
	else {
		rows = pattern.getNumberOfScanPoints();
		cols = pattern.getNumberOfScanLines();
	}

	auto size = getPatternBsegmCount();
	Mat enface = Mat::zeros(rows, cols, CV_8UC1);

	for (int i = 0; i < size; i++) {
		auto bsegm = getPatternBsegm(i);
		if (bsegm != nullptr) {
			int x1, x2;
			Point disc1, disc2;

			output = bsegm->getMaxValueLine(OcularLayerType::IOS, OcularLayerType::BMO, pixels);
			lines.push_back(std::move(pixels));
			flags.push_back(output);

			if (bsegm->getOpticNerveDiscRange(x1, x2)) {
				disc1.x = (int)((float)x1 / pattern.getNumberOfScanPoints() * d_ptr->enfaceWidth + 0.5f);
				disc1.y = (int)((float)i / (pattern.getNumberOfScanLines() - 1) * d_ptr->enfaceHeight + 0.5f);
				disc2.x = (int)((float)x2 / pattern.getNumberOfScanPoints() *d_ptr->enfaceWidth + 0.5f);
				disc2.y = (int)((float)i / (pattern.getNumberOfScanLines() - 1) * d_ptr->enfaceHeight + 0.5f);

				if (pattern.isVerticalScan()) {
					std::swap(disc1.x, disc1.y);
					std::swap(disc2.x, disc2.y);
				}
				if (x1 > 1 && x2 > 1 && i >= size / 3 && i <= size / 3 * 2) {
					discVector.insert(discVector.begin(), disc1);
					discVector.insert(discVector.end(), disc2);
				}
			}
		}
		else {
			return false;
		}
	}

	if (pattern.isHorizontalScan()) {
		if (rows != lines.size() || lines.size() <= 0) {
			LogW() << "BMO Enface lines are insufficient, rows: " << rows << ", lines: " << lines.size();
			return false;
		}

		for (int r = 0; r < rows; r++) {
			auto size = lines[r].size();
			if (cols != size) {
				LogW() << "BMO Enface line size is not matched, row: " << r << ", cols: " << cols << ", size: " << lines[r].size();
				return false;
			}

			auto data = lines[r].data();
			auto iptr = (unsigned char*)enface.ptr(r);
			memcpy(iptr, data, size * sizeof(uint8_t));
		}
	}
	else {
		if (cols != lines.size() || lines.size() <= 0) {
			LogW() << "BMO Enface lines are insufficient, cols: " << cols << ", lines: " << lines.size();
			return false;
		}

		for (int c = 0; c < cols; c++) {

			if (rows != lines[c].size()) {
				LogW() << "BMO Enface line size is not matched, col: " << c << ", rows: " << rows << ", size: " << lines[c].size();
				return false;
			}

			auto data = lines[c].data();
			for (int r = 0; r < rows; r++) {
				enface.at<unsigned char>(r, c) = data[r];
			}
		}
	}
	cv::resize(enface, enface, Size(d_ptr->enfaceHeight, d_ptr->enfaceWidth), INTER_CUBIC);

	getImpl().enfaceBMO = enface;
	getImpl().discPoint = discVector;

	return true;
}


bool segm_proc::OpticDiscSession::elaborateDiscRange(OctScanPattern pattern)
{
	Mat enfaceImg;
	int rows, cols;
	bool horizontal;

	if (pattern.isHorizontalScan()) {
		rows = pattern.getNumberOfScanLines();
		cols = pattern.getNumberOfScanPoints();
		horizontal = true;
	}
	else {
		rows = pattern.getNumberOfScanPoints();
		cols = pattern.getNumberOfScanLines();
		horizontal = false;
	}
	getImpl().enfaceBMO.copyTo(enfaceImg);

	preprocessingEnface(enfaceImg); //Thresholding and Ellipse Mask
	findSmoothContour(enfaceImg);	

	vector<Point> resizePoint;
	Mat resizeDisc = Mat::zeros(rows, cols, CV_8U);		//make image for detecting disc point 
	
	for (auto iter : getImpl().smoothContour) {
		float ratioX = (float)cols / (float)enfaceImg.cols;
		float ratioY = (float)rows / (float)enfaceImg.rows;
		cv::Point disc;

		disc.x = (int)((float)iter.x * ratioX);
		disc.y = (int)((float)iter.y * ratioY);

		resizePoint.push_back(disc);
	}
	cv::fillConvexPoly(resizeDisc, resizePoint, cv::Scalar(255, 255, 255)); 

	modifyDiscPoint(resizeDisc, rows, cols, horizontal);
	
	return true;
}

bool segm_proc::OpticDiscSession::findSmoothContour(Mat& enfaceImg)
{
	Mat distanceImg;
	vector<vector<Point> > contourPoint;
	vector<vector<Point> > contourDistanceImg;

	findContours(enfaceImg, contourPoint, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
	Mat contourImg = Mat::zeros(enfaceImg.size(), CV_8U);
	for (size_t i = 0; i < contourPoint.size(); i++)
	{
		drawContours(contourImg, contourPoint, static_cast<int>(i), Scalar(static_cast<int>(i) + 1), -1);
	}

	cv::threshold(contourImg, contourImg, 0, 255, THRESH_BINARY);
	distanceTransform(contourImg, distanceImg, DIST_L2, 3);

	if (getImpl().discPoint.size() <= 6) {
		double radius;
		int maxIdx[2];
		minMaxIdx(distanceImg, NULL, &radius, NULL, maxIdx);

		Point center(maxIdx[1], maxIdx[0]);
		cv::Mat elipseMask = cv::Mat::ones(enfaceImg.size(), CV_8UC1);

		cv::ellipse(elipseMask, center, Size((int)radius, (int)(radius * 1.3)), 180, 0, 360, Scalar(0, 0, 0), -1);
		distanceImg.setTo(0, elipseMask);
	}

	normalize(distanceImg, distanceImg, 0, 1.0, NORM_MINMAX);
	threshold(distanceImg, distanceImg, 0.4, 255, THRESH_BINARY);
	distanceImg.convertTo(distanceImg, CV_8UC1);

	vector<Vec4i> hierarchy;
	findContours(distanceImg, contourDistanceImg, hierarchy, RETR_TREE, CHAIN_APPROX_NONE, Point(0, 0));

	if (contourDistanceImg.size() < 1) {
		return false;
	}

	vector<Point> longContour = contourDistanceImg[0];
	for (auto iter : contourDistanceImg) {
		if (iter.size() > longContour.size()) {
			longContour = iter;
		}
	}

	vector<Point> scaleContour;
	cv::Rect rct = cv::boundingRect(longContour);

	std::vector<cv::Point> dc_contour;
	cv::Point rct_offset(-rct.tl().x, -rct.tl().y);

	dc_contour.clear();
	dc_contour.resize(longContour.size());
	for (int j = 0; j < longContour.size(); j++)
		dc_contour[j] = longContour[j] + rct_offset;

	std::vector<cv::Point> dc_contour_scale(dc_contour.size());

	float scale = 1.71f;
	for (int i = 0; i < dc_contour.size(); i++)
		dc_contour_scale[i] = dc_contour[i] * scale;

	cv::Rect rct_scale = cv::boundingRect(dc_contour_scale);

	cv::Point offset((rct.width - rct_scale.width) / 2, (rct.height - rct_scale.height) / 2);
	offset -= rct_offset;
	scaleContour.clear();
	scaleContour.resize(dc_contour_scale.size());

	for (int i = 0; i < dc_contour_scale.size(); i++)
	{
		scaleContour[i] = dc_contour_scale[i] + offset;
	}

	int k = 65;
	cv::Mat roughDisc;
	roughDisc = cv::Mat(scaleContour);
	vector<vector<Point> > smoothDisc(1);
	roughDisc.copyTo(smoothDisc[0]);

	cv::copyMakeBorder(roughDisc, roughDisc, (k - 1) / 2, (k - 1) / 2, 0, 0, cv::BORDER_WRAP);
	cv::blur(roughDisc, roughDisc, cv::Size(1, k), cv::Point(-1, -1));
	roughDisc.rowRange(cv::Range((k - 1) / 2, 1 + roughDisc.rows - (k - 1) / 2)).copyTo(smoothDisc[0]);

	contourImg = Scalar(0);
	for (size_t i = 0; i < smoothDisc.size(); i++)
	{
		drawContours(contourImg, smoothDisc, static_cast<int>(i), Scalar(255, 255, 255), -1);
	}

	getImpl().smoothContour = smoothDisc[0];

	return true;
}

bool segm_proc::OpticDiscSession::preprocessingEnface(Mat& enfaceImg)
{
	equalizeHist(enfaceImg, enfaceImg);
	auto clahe = cv::createCLAHE(2.0, cv::Size(11, 11));
	clahe->apply(enfaceImg, enfaceImg);

	GaussianBlur(enfaceImg, enfaceImg, Size(33, 33), 0);
	cv::adaptiveThreshold(enfaceImg, enfaceImg, 255, cv::ADAPTIVE_THRESH_MEAN_C, cv::THRESH_BINARY_INV, 57, 0);

	cv::Mat elipseMask = cv::Mat::ones(enfaceImg.size(), CV_8UC1);
	int majorAxis, minorAxis;
	if (getImpl().discPoint.size() > 6) {
		auto rect = fitEllipseDirect(getImpl().discPoint);
		majorAxis = (int)(rect.size.height / 2.0f);
		minorAxis = (int)(rect.size.width / 2.0f);

		majorAxis = (int)(majorAxis * 1.25f);
		minorAxis = (int)(minorAxis * 1.3f);
		
		cv::ellipse(elipseMask, rect.center, Size(minorAxis, majorAxis), rect.angle, 0, 360, Scalar(0, 0, 0), -1);
		enfaceImg.setTo(0, elipseMask);
	}
	else {
		circle(elipseMask, Point(enfaceImg.rows / 2, enfaceImg.cols / 2), enfaceImg.cols / 4, Scalar(0, 0, 0), -1);
		enfaceImg.setTo(0, elipseMask);
	}

	Mat ker = getStructuringElement(MORPH_ELLIPSE, Size(11, 11), Point(1, 1));
	cv::morphologyEx(enfaceImg, enfaceImg, MORPH_CLOSE, ker, Point(-1, -1), 1);

	return true;
}

bool segm_proc::OpticDiscSession::modifyDiscPoint(Mat& resizeDisc, int rows, int cols, bool horizontal)
{
	if (horizontal)
	{
		for (int i = 0; i < rows; i++) {
			cv::Point pt1, pt2;
			cv::Point disc1 = { -1, -1 };
			cv::Point disc2 = { -1, -1 };

			bool found = FALSE;
			bool fin = FALSE;

			pt1.x = 0;
			pt1.y = i;

			pt2.x = cols - 1;
			pt2.y = i;

			LineIterator lineItDisc(resizeDisc, pt1, pt2, 4);

			for (int k = 0; k < lineItDisc.count; k++, ++lineItDisc)
			{
				if (resizeDisc.at<uchar>(lineItDisc.pos()) > 0 && found == FALSE)
				{
					disc1 = lineItDisc.pos();
					found = TRUE;
					fin = FALSE;
				}
				if (resizeDisc.at<uchar>(lineItDisc.pos()) <= 0 && found == TRUE)
				{
					disc2 = lineItDisc.pos();
					found = FALSE;
					fin = TRUE;
					break;
				}
			}

			auto bsegm = getPatternBsegm(i);

			bsegm->setOpticNerveDiscRange(disc1.x, disc2.x);
			bsegm->elaborateParams(bsegm->getRetinaLayers()->getILM(), bsegm->getRetinaLayers()->getBRM());
		}
	}
	else
	{
		for (int i = 0; i < cols; i++) {
			cv::Point pt1, pt2;
			cv::Point disc1 = { -1, -1 };
			cv::Point disc2 = { -1, -1 };

			bool found = FALSE;
			bool fin = FALSE;

			pt1.x = i;
			pt1.y = 0;

			pt2.x = i;
			pt2.y = rows - 1;

			LineIterator lineItDisc(resizeDisc, pt1, pt2, 4);

			for (int k = 0; k < lineItDisc.count; k++, ++lineItDisc)
			{
				if (resizeDisc.at<uchar>(lineItDisc.pos()) > 0 && found == FALSE)
				{
					disc1 = lineItDisc.pos();
					found = TRUE;
					fin = FALSE;
				}
				if (resizeDisc.at<uchar>(lineItDisc.pos()) <= 0 && found == TRUE)
				{
					disc2 = lineItDisc.pos();
					found = FALSE;
					fin = TRUE;
					break;
				}
			}

			auto bsegm = getPatternBsegm(i);

			bsegm->setOpticNerveDiscRange(disc1.y, disc2.y);
			bsegm->elaborateParams(bsegm->getRetinaLayers()->getILM(), bsegm->getRetinaLayers()->getBRM());
		}
	}

	return true;
}


bool segm_proc::OpticDiscSession::adjustOpticDiscSet(void)
{
	return true;
}


bool segm_proc::OpticDiscSession::filterOpticDiscSet(void)
{
	auto list = std::vector<int>();
	int size = getPatternBsegmCount();
	for (int i = 0; i < size; i++) {
		auto p = getPatternBsegm(i);
		if (p) {
			if (p->isOpticNerveDisc()) {
				list.push_back(i);
			}
		}
	}

	float rangeY = getPatternBsegm(0)->getPatternDescript().getScanRangeY();
	int linePerMM = (int)ceil(size / rangeY);
	int emptyLinesMax = min(max((int)(linePerMM * 0.5f), 3), 9);
	// int discLinesMin = min(max((int)(linePerMM * 0.35f), 3), 9);

	// const int EMPTY_DISC_LINES_MAX = 5; //  3;
	const int VALID_DISC_LINES_MIN = 3; // 5;

	auto founds = list.size();
	if (founds > 0)
	{
		int cidx = list[founds / 2];
		int none = 0;
		for (int k = cidx; k >= 0; k--) {
			auto p = getPatternBsegm(k);
			if (p && p->isOpticNerveDisc()) {
				none = 0;
			}
			else {
				if (++none > emptyLinesMax) {
					for (; k >= 0; k--) {
						getPatternBsegm(k)->clearOpticNerveRange();
					}
				}
			}
		}

		none = 0;
		for (int k = cidx; k < size; k++) {
			auto p = getPatternBsegm(k);
			if (p && p->isOpticNerveDisc()) {
				none = 0;
			}
			else {
				if (++none > emptyLinesMax) {
					for (; k < size; k++) {
						getPatternBsegm(k)->clearOpticNerveRange();
					}
				}
			}
		}

		int count = 0;
		for (int i = 0; i < size; i++) {
			auto p = getPatternBsegm(i);
			if (p && p->isOpticNerveDisc()) {
				count++;
			}
		}

		if (count < VALID_DISC_LINES_MIN) {
			for (int i = 0; i < size; i++) {
				auto p = getPatternBsegm(i);
				if (p && p->isOpticNerveDisc()) {
					getPatternBsegm(i)->clearOpticNerveRange();
				}
			}
			return false;
		}
		return true;
	}
	return false;
}


OpticDiscSession::OpticDiscSessionImpl & segm_proc::OpticDiscSession::getImpl(void)
{
	return *d_ptr;
}
