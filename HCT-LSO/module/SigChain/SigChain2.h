#pragma once

// Warning diabled caused by any class members with std container classes 
// not being exported from a dll. 
#pragma warning(disable:4251)

// Warning diabled caused by The file contains a character that cannot
// be represented in the current code page (code page number).
#pragma warning (disable:4819)

#ifdef SIGCHAIN_EXPORTS
#define SIGCHAIN_DLL_API		__declspec(dllexport)
#else
#define SIGCHAIN_DLL_API		__declspec(dllimport)
#endif

#include "wso_domain.h"
#include "cpp_util.h"
/*
#include "wso_config.h"
#include "wso_board.h"
#include "cpp_util.h"
#include "sig_proc.h"
*/

#include <memory>
#include <vector>
#include <chrono>
#include <mutex>


namespace sig_chain
{
	using namespace wso_domain;
	using namespace cpp_util;
	using namespace std;
	/*
	using namespace wso_config;
	using namespace wso_board;

	using namespace sig_proc;
	*/

	// Frame Buffer configuration.
	///////////////////////////////////////////////////////////////////////////////////////////////
	constexpr int FRAME_DATA_LINE_SIZE = LINE_CAMERA_CCD_PIXELS;
	constexpr int FRAME_DATA_LINES_MAX = BSCAN_LATERAL_SIZE_MAX;

	constexpr int FRAME_DATA_PREVIEW_WIDTH = FRAME_DATA_LINE_SIZE;
	constexpr int FRAME_DATA_PREVIEW_HEIGHT = 512;
	constexpr int FRAME_DATA_PREVIEW_DEPTH = 1;

	// Preview frames wait in a ring of whole frames until the GPU has taken them. The ring is
	// as deep as the enface pattern has lines (64 or more), which is too much memory once a
	// preview frame is taller than the regular preview. It then gets this many frames, enough
	// for the most a capture delivers at once: each preview line scanned five times over.
	constexpr int FRAME_DATA_PREVIEW_DEPTH_FOR_TALL_FRAMES = 32;

	constexpr int FRAME_DATA_ENFACE_WIDTH = FRAME_DATA_LINE_SIZE;
	constexpr int FRAME_DATA_ENFACE_HEIGHT = 256;
	constexpr int FRAME_DATA_ENFACE_DEPTH = 64;

	constexpr int FRAME_DATA_MEASURE_WIDTH = FRAME_DATA_LINE_SIZE;
	constexpr int FRAME_DATA_MEASURE_HEIGHT = 1024;
	constexpr int FRAME_DATA_MEASURE_DEPTH = 1;

	// constexpr int FRAME_BUFFER_LIST_SIZE_MAX = 256; // 128; // 64; // 16; // 10;


	// Default Task plans
	////////////////////////////////////////////////////////////////////////////////////////////////
	constexpr int TASK_PLAN_DATA_WIDTH_PREVIEW = LINE_CAMERA_CCD_PIXELS;
	constexpr int TASK_PLAN_DATA_HEIGHT_PREVIEW = PATTERN_PREVIEW_ASCAN_POINTS;

	constexpr int TASK_PLAN_DATA_WIDTH_MEASURE1 = LINE_CAMERA_CCD_PIXELS;
	constexpr int TASK_PLAN_DATA_HEIGHT_MEASURE1 = 1024; // PATTERN_ASCAN_POINTS1;
	constexpr int TASK_PLAN_DATA_WIDTH_MEASURE2 = LINE_CAMERA_CCD_PIXELS;
	constexpr int TASK_PLAN_DATA_HEIGHT_MEASURE2 = 512; // PATTERN_ASCAN_POINTS2;
	constexpr int TASK_PLAN_DATA_WIDTH_MEASURE3 = LINE_CAMERA_CCD_PIXELS;
	constexpr int TASK_PLAN_DATA_HEIGHT_MEASURE3 = 384; // PATTERN_ASCAN_POINTS3;

	constexpr int TASK_PLAN_DATA_WIDTH_ENFACE = LINE_CAMERA_CCD_PIXELS;
	constexpr int TASK_PLAN_DATA_HEIGHT_ENFACE = PATTERN_ENFACE_ASCAN_POINTS;


	// FFT transform configuration.
	/////////////////////////////////////////////////////////////////////////////////////////////////
	constexpr float FFT_OUTPUT_REAL_VALUE_MIN = -2048.0f;
	constexpr float FFT_OUTPUT_REAL_VALUE_MAX = +2048.0f;
	constexpr float FFT_OUTPUT_IMAG_VALUE_MIN = -2048.0f;
	constexpr float FFT_OUTPUT_IMAG_VALUE_MAX = +2048.0f;

	constexpr int FFT_OUTPUT_LINE_SIZE_MAX = FRAME_DATA_LINES_MAX;
	constexpr int FFT_OUTPUT_LINES_NUM = (FRAME_DATA_LINE_SIZE / 2 + 1);

	constexpr int FFT_IMAGE_ROW_SIZE_FOR_ENFACE = 768;
	constexpr int FFT_IMAGE_ROW_SIZE_FOR_PREVIEW = 768; // 512;
	constexpr int FFT_IMAGE_ROW_SIZE_FOR_MEASURE = 768;
	constexpr int FFT_IMAGE_ROW_SIZE = FFT_IMAGE_ROW_SIZE_FOR_MEASURE;
	constexpr int FFT_IMAGE_ROW_OFFSET = 24; // (FFT_OUTPUT_LINES_NUM - FFT_IMAGE_ROW_SIZE - 24);
	constexpr int FFT_IMAGE_ROW_OFFSET_FOR_ACA_LINE_PREVIEW = 128;// (FFT_IMAGE_ROW_SIZE_FOR_MEASURE + FFT_IMAGE_ROW_OFFSET - FFT_IMAGE_ROW_SIZE_FOR_PREVIEW);
	constexpr int FFT_IMAGE_ROW_START = FFT_IMAGE_ROW_OFFSET;

	constexpr int FFT_IMAGE_WIDTH_MAX = BSCAN_LATERAL_SIZE_MAX;
	constexpr int FFT_IMAGE_HEIGHT_MAX = FFT_IMAGE_ROW_SIZE_FOR_MEASURE;

	// Full range B-scan: every depth bin of the complex FFT is imaged, negative depths on top
	// and the zero delay on the center row, so the image is as tall as the spectrum is long.
	constexpr int FFT_IMAGE_ROW_SIZE_FOR_FULL_RANGE = FRAME_DATA_LINE_SIZE;
	constexpr int FFT_IMAGE_ROW_OFFSET_FOR_FULL_RANGE = 0;


	// Magnitude Histogram for adaptive gray scaling. 
	///////////////////////////////////////////////////////////////////////////////////////////
	constexpr int MAGNITUDE_SCAN_LINES_NUM = 64;
	constexpr int MAGNITUDE_HISTOGRAM_BINS = 4096; // 2048; // 512; // 256; // 512;
	constexpr int MAGNITUDE_HISTOGRAM_TAGS = 4;
	constexpr int MAGNITUDE_HISTOGRAM_SIZE = (MAGNITUDE_HISTOGRAM_BINS + MAGNITUDE_HISTOGRAM_TAGS);
	constexpr int MAGNITUDE_VALUE_DIVIDER = 20; // 40; // 20;
	constexpr float MAGNITUDE_LOG_SCALER = 10000.0f;

	constexpr int MAGNITUDE_BLOCK_ITEMS = 4;
	constexpr int MAGNITUDE_BLOCK_BUFFER_SIZE = (MAGNITUDE_BLOCK_ITEMS * MAGNITUDE_SCAN_LINES_NUM);

	constexpr int MAGNITUDE_EXCEPT_SIDE_CORNEA = 12;
	constexpr int MAGNITUDE_START_LINES_CORNEA = (MAGNITUDE_EXCEPT_SIDE_CORNEA);
	constexpr int MAGNITUDE_CLOSE_LINES_CORNEA = (MAGNITUDE_SCAN_LINES_NUM - MAGNITUDE_EXCEPT_SIDE_CORNEA);
	constexpr int MAGNITUDE_EXCEPT_HALF_CENTER = (3);
	constexpr int MAGNITUDE_START_CENTER_BLOCK = (MAGNITUDE_SCAN_LINES_NUM / 2 - MAGNITUDE_EXCEPT_HALF_CENTER);
	constexpr int MAGNITUDE_CLOSE_CENTER_BLOCK = (MAGNITUDE_SCAN_LINES_NUM / 2 + MAGNITUDE_EXCEPT_HALF_CENTER);

	constexpr float MAGNITUDE_SNR_BASE = 20.0f;
	constexpr float MAGNITUDE_SNR_MIN = 22.0f;
	constexpr float MAGNITUDE_SNR_MAX = 49.0f; // 33.0f;

	constexpr int MAGNITUDE_NOISE_VALUE_MAX = 480;

	constexpr float IMAGE_QUALITY_SNR_MIN = 14.0f; // 22.0f; // 10.0f;
	constexpr float IMAGE_QUALITY_SNR_MAX = 49.0f; // 35.0f; // 33.0f;
	constexpr float IMAGE_QUALITY_SNR_MIN_SLOW = 14.0f; // 22.0f; // 10.0f;
	constexpr float IMAGE_QUALITY_SNR_MAX_SLOW = 44.0f; // 52.0f; // 44.0f; // 52.0f; // 35.0f; // 33.0f;
	constexpr float IMAGE_QUALITY_SNR_MIN_NORMAL = 14.0f; // 22.0f; // 10.0f;
	constexpr float IMAGE_QUALITY_SNR_MAX_NORMAL = 42.0f; // 49.0f; // 42.0f; // 49.0f; // 35.0f; // 33.0f;
	constexpr float IMAGE_QUALITY_SNR_MIN_FAST = 14.0f; // 22.0f; // 10.0f;
	constexpr float IMAGE_QUALITY_SNR_MAX_FAST = 38.0f; // 43.0f; //  38.0f; // 43.0f; // 35.0f; // 33.0f;
	// FASTER starts from the FAST values; not tuned on the instrument yet.
	constexpr float IMAGE_QUALITY_SNR_MIN_FASTER = IMAGE_QUALITY_SNR_MIN_FAST;
	constexpr float IMAGE_QUALITY_SNR_MAX_FASTER = IMAGE_QUALITY_SNR_MAX_FAST;
	constexpr float IMAGE_QUALITY_INDEX_MIN = 0.0f;
	constexpr float IMAGE_QUALITY_INDEX_MAX = 10.0f;
	constexpr float IMAGE_QUALITY_INDEX_SIZE = (IMAGE_QUALITY_INDEX_MAX - IMAGE_QUALITY_INDEX_MIN);

	constexpr float GRAY_SCALE_GROUND_SIZE_RATIO = 0.45f; // 0.45f; // 0.65f;
	constexpr float GRAY_SCALE_SIGNAL_SIZE_RATIO = 0.001f; // 0.005f; // 0.001f; // 0.005f;

	constexpr float GRAY_SCALE_LOG_RANGE_RETINA_SLOW = 1.90f; // 1.35f;
	constexpr float GRAY_SCALE_LOG_RANGE_CORNEA_SLOW = 1.90f; // 0.95f;
	constexpr float GRAY_SCALE_LOG_RANGE_RETINA_NORMAL = 1.80f; // 1.25f;
	constexpr float GRAY_SCALE_LOG_RANGE_CORNEA_NORMAL = 1.80f; // 0.90f;
	constexpr float GRAY_SCALE_LOG_RANGE_RETINA_FAST = 1.55f; // 1.00f;
	constexpr float GRAY_SCALE_LOG_RANGE_CORNEA_FAST = 1.55f; // 0.75f;
	constexpr float GRAY_SCALE_LOG_RANGE_RETINA_FASTER = GRAY_SCALE_LOG_RANGE_RETINA_FAST;
	constexpr float GRAY_SCALE_LOG_RANGE_CORNEA_FASTER = GRAY_SCALE_LOG_RANGE_CORNEA_FAST;

	constexpr float GRAY_SCALE_LOG_RANGE_MIN = 1.65f; // 1.0f; // 1.25f;
	constexpr float GRAY_SCALE_LOG_VALUE_MIN = 2.35f;
	constexpr float GRAY_SCALE_LOG_VALUE_MAX = 4.50f;
	constexpr float GRAY_SCALE_LOG_VALUE_RANGE = (GRAY_SCALE_LOG_VALUE_MAX - GRAY_SCALE_LOG_VALUE_MIN);


	// Frame Image Buffer configuration.
	//////////////////////////////////////////////////////////////////////////////////////////
	// A frame image holds one B-scan with a column per A-line, so its buffers are sized for
	// the scan at hand (ImageBuffer::setImageLines) rather than for the widest B-scan. They
	// are never smaller than for this many A-lines, which is what every image used to have.
	constexpr int FRAME_IMAGE_LINES_MIN = 1024;
	constexpr int FRAME_IMAGE_BUFFER_SIZE = (FRAME_IMAGE_LINES_MIN * FFT_IMAGE_HEIGHT_MAX);
	constexpr int FRAME_IMAGE_INTENSITY_SIZE = (FRAME_IMAGE_LINES_MIN * FFT_OUTPUT_LINES_NUM);

	constexpr int IMAGE_BUFFER_LIST_SIZE_FOR_PREVIEW = 10; // 8;
	constexpr int IMAGE_BUFFER_LIST_SIZE_FOR_MEASURE = 64; // 32; // 8;
	constexpr int IMAGE_BUFFER_LIST_SIZE_FOR_ENFACE = 16; // 8;
}