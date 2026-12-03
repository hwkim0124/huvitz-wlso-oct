#pragma once

#include "PatientDefines.h"

#include <string>
#include <map>


namespace wso_domain
{
	// Line Camera
	//////////////////////////////////////////////////////////////////////////////////////////////////////////
	constexpr int LINE_CAMERA_CCD_PIXELS = 2048;
	constexpr unsigned short LINE_CAMERA_PIXEL_VALUE_MAX = 4096;
	// The most A-scans a B-scan can have. Buffers that hold a B-scan are sized for the scan
	// at hand, not for this limit.
	constexpr int BSCAN_LATERAL_SIZE_MAX = 8192;


	// Default Pattern preview, enface settings. 
	///////////////////////////////////////////////////////////////////////////////////////////
	constexpr int PATTERN_PREVIEW_LATERAL_POINTS = 1024; // 512;
	constexpr int PATTERN_PREVIEW_ASCAN_POINTS = PATTERN_PREVIEW_LATERAL_POINTS;
	constexpr int PATTERN_PREVIEW_IMAGE_WIDTH = PATTERN_PREVIEW_LATERAL_POINTS;
	// constexpr int PATTERN_PREVIEW_IMAGE_HEIGHT = PATTERN_PREVIEW_AXIAL_POINTS; // within fft output line size. 

	// Frames grabbed of each HD preview line at capture when preview averaging is on. Every
	// repeat takes a grab buffer of its own, so the count a protocol may ask for is limited.
	constexpr int PATTERN_PREVIEW_AVERAGE_SIZE = 5;
	constexpr int PATTERN_PREVIEW_AVERAGE_SIZE_MAX = 10;
	constexpr int PATTERN_PREVIEW_HISTORY_SIZE = 10;
	constexpr float PATTERN_PREVIEW_RANGE_X = 6.0f;

	constexpr float PATTERN_ENFACE_RANGE_X = 6.0f;
	constexpr float PATTERN_ENFACE_RANGE_Y = 6.0f;
	constexpr int PATTERN_ENFACE_ASCAN_POINTS = 256;
	constexpr int PATTERN_ENFACE_BSCAN_LINES = 64; // 96; // 128;

	constexpr int PATTERN_ENFACE_IMAGE_WIDTH = PATTERN_ENFACE_ASCAN_POINTS;
	constexpr int PATTERN_ENFACE_IMAGE_HEIGHT = PATTERN_ENFACE_BSCAN_LINES;


	// OCT Parameters
	//////////////////////////////////////////////////////////////////////////////////////////////////////////
	constexpr double RESAMPLE_INIT_PARAM1 = 800.752136;
	constexpr double RESAMPLE_INIT_PARAM2 = 0.047172;
	constexpr double RESAMPLE_INIT_PARAM3 = -0.000003;
	constexpr double RESAMPLE_INIT_PARAM4 = 0.000000;

	constexpr double PHASE_SHIFT_INIT_PARAM1 = -9.2;
	constexpr double PHASE_SHIFT_INIT_PARAM2 = +2.3;
	constexpr double PHASE_SHIFT_INIT_PARAM3 = 0.0;


	// OCT Calibration Parameters 
	//////////////////////////////////////////////////////////////////////////////////////////////////////////
	constexpr int OCT_SPECTROMETER_COEFFS_SIZE = 4;
	constexpr int OCT_DISPERSION_PHASE_SHIFT_COEFFS_SIZE = 3;


	// Full Range Scanning (reference phase ramp, spectrum pre-filters and lateral sideband filter)
	//////////////////////////////////////////////////////////////////////////////////////////////////////////
	constexpr int OCT_FULL_RANGE_PHASE_BASE = -32767;
	constexpr int OCT_FULL_RANGE_PHASE_INC = 4;
	constexpr int OCT_FULL_RANGE_PHASE_SLEW_US = 5000;
	constexpr int OCT_FULL_RANGE_PHASE_INC_COUNT_MARGIN = 4;
	constexpr float OCT_FULL_RANGE_LATERAL_CUTOFF = 3.125f;
	constexpr float OCT_FULL_RANGE_LATERAL_CUTOFF_MAX = 50.0f;
	constexpr int OCT_FULL_RANGE_LATERAL_CUTOFF_BINS_MIN = 2;
	constexpr int OCT_FULL_RANGE_AXIAL_FLATTEN_WINDOW = 500;
	constexpr int OCT_FULL_RANGE_AXIAL_FLATTEN_WINDOW_MIN = 2;
	constexpr int OCT_FULL_RANGE_AXIAL_FLATTEN_WINDOW_MAX = LINE_CAMERA_CCD_PIXELS;
	// At twice the A-line count of a B-scan the moving average covers the whole B-scan for
	// every A-line, so the largest width subtracts the mean spectrum of any B-scan.
	constexpr int OCT_FULL_RANGE_MOVING_BACKGROUND_WINDOW = 3;
	constexpr int OCT_FULL_RANGE_MOVING_BACKGROUND_WINDOW_MIN = 2;
	constexpr int OCT_FULL_RANGE_MOVING_BACKGROUND_WINDOW_MAX = (BSCAN_LATERAL_SIZE_MAX * 2);


	// Trigger Step by Scan speed. 
	//////////////////////////////////////////////////////////////////////////////////////////////////////////
	constexpr float OCT_TRIGGER_TIME_STEP_US_SLOW = 66.6f; // 78.0
	constexpr float OCT_TRIGGER_TIME_STEP_US_NORMAL = 38.4f; // 38.6  42.0;
	constexpr float OCT_TRIGGER_TIME_STEP_US_FAST = 12.5f; // 14.8f; // 16.0; // 15.0;
	constexpr float OCT_TRIGGER_TIME_STEP_US_FASTER = 7.8f;

	constexpr float OCT_LINE_CAMERA_EXPOSURE_US_SLOW = 64.0f;
	constexpr float OCT_LINE_CAMERA_EXPOSURE_US_NORMAL = 37.0f; // 13.7f; // 37.0f;
	constexpr float OCT_LINE_CAMERA_EXPOSURE_US_FAST = 11.5f; // 13.7f; // 7.5f; // 13.7f;
	constexpr float OCT_LINE_CAMERA_EXPOSURE_US_FASTER = 6.7f;

	constexpr int OCT_TRIGGER_FORE_PADDING_POINTS_FASTER = 64;
	constexpr int OCT_TRIGGER_FORE_PADDING_POINTS_FAST = 31;		// 500us // 16
	constexpr int OCT_TRIGGER_FORE_PADDING_POINTS_NORMAL = 15;		// 500us // 42
	constexpr int OCT_TRIGGER_FORE_PADDING_POINTS_SLOW = 9;		// 500us // 78

	constexpr int OCT_TRIGGER_POST_PADDING_POINTS_FASTER = 2;
	constexpr int OCT_TRIGGER_POST_PADDING_POINTS_FAST = 2;		// 500us // 16
	constexpr int OCT_TRIGGER_POST_PADDING_POINTS_NORMAL = 2;		// 500us // 42
	constexpr int OCT_TRIGGER_POST_PADDING_POINTS_SLOW = 2;		// 500us // 78


	// Pattern description Name
	/////////////////////////////////////////////////////////////////////////////////////////////
	constexpr const char* PATTERN_MACULAR_POINT_NAME = "Macular Point";
	constexpr const char* PATTERN_MACULAR_LINE_NAME = "Macular Line";
	constexpr const char* PATTERN_MACULAR_CROSS_NAME = "Macular Cross";
	constexpr const char* PATTERN_MACULAR_RASTER_NAME = "Macular Raster";
	constexpr const char* PATTERN_MACULAR_RADIAL_NAME = "Macular Radial";
	constexpr const char* PATTERN_MACULAR_CUBE_NAME = "Macular Cube";
	constexpr const char* PATTERN_MACULAR_ANGIO_NAME = "Macular Angio";
	constexpr const char* PATTERN_MACULAR_MULTI_LINE_NAME = "Macular Multi-Line";
	constexpr const char* PATTERN_MACULAR_CROSS_LINE_NAME = "Macular Cross-Line";

	constexpr const char* PATTERN_DISC_POINT_NAME = "Disc Point";
	constexpr const char* PATTERN_DISC_LINE_NAME = "Disc Line";
	constexpr const char* PATTERN_DISC_CROSS_NAME = "Disc Cross";
	constexpr const char* PATTERN_DISC_RASTER_NAME = "Disc Raster";
	constexpr const char* PATTERN_DISC_RADIAL_NAME = "Disc Radial";
	constexpr const char* PATTERN_DISC_CIRCLE_NAME = "Disc Circle";
	constexpr const char* PATTERN_DISC_CUBE_NAME = "Disc Cube";
	constexpr const char* PATTERN_DISC_ANGIO_NAME = "Disc Angio";
	constexpr const char* PATTERN_DISC_MULTI_LINE_NAME = "Disc Multi-Line";
	constexpr const char* PATTERN_DISC_CROSS_LINE_NAME = "Disc Cross-Line";

	constexpr const char* PATTERN_FUNDUS_POINT_NAME = "Fundus Point";
	constexpr const char* PATTERN_FUNDUS_LINE_NAME = "Fundus Line";
	constexpr const char* PATTERN_FUNDUS_CROSS_NAME = "Fundus Cross";
	constexpr const char* PATTERN_FUNDUS_RASTER_NAME = "Fundus Raster";
	constexpr const char* PATTERN_FUNDUS_RADIAL_NAME = "Fundus Radial";
	constexpr const char* PATTERN_FUNDUS_CUBE_NAME = "Fundus Cube";
	constexpr const char* PATTERN_FUNDUS_ANGIO_NAME = "Fundus Angio";
	constexpr const char* PATTERN_FUNDUS_MULTI_LINE_NAME = "Fundus Multi-Line";
	constexpr const char* PATTERN_FUNDUS_CROSS_LINE_NAME = "Fundus Cross-Line";
	constexpr const char* PATTERN_FUNDUS_FULL_LINE_NAME = "Fundus FR Line";
	constexpr const char* PATTERN_FUNDUS_FULL_MULTI_NAME = "Fundus FR Multi";
	constexpr const char* PATTERN_FUNDUS_FULL_CROSS_NAME = "Fundus FR Cross";

	constexpr const char* PATTERN_ANTERIOR_POINT_NAME = "Anterior Point";
	constexpr const char* PATTERN_ANTERIOR_LINE_NAME = "Anterior Line";
	constexpr const char* PATTERN_ANTERIOR_CROSS_NAME = "Anterior Cross";
	constexpr const char* PATTERN_ANTERIOR_RADIAL_NAME = "Anterior Radial";
	constexpr const char* PATTERN_ANTERIOR_CUBE_NAME = "Anterior Cube";
	constexpr const char* PATTERN_ANTERIOR_ANGIO_NAME = "Anterior Angio";
	constexpr const char* PATTERN_ANTERIOR_CROSS_LINE_NAME = "Anterior Cross-Line";
	constexpr const char* PATTERN_ANTERIOR_FULL_LINE_NAME = "Anterior FR Line";
	constexpr const char* PATTERN_ANTERIOR_FULL_RADIAL_NAME = "Anterior FR Radial";
	constexpr const char* PATTERN_ANTERIOR_FULL_CROSS_NAME = "Anterior FR Cross";

	constexpr const char* PATTERN_ANTERIOR_CHAMBER_NAME = "Anterior Chamber";
	constexpr const char* PATTERN_ANTERIOR_WIDE_NAME = "Anterior Wide";
	constexpr const char* PATTERN_ANTERIOR_AL_NAME = "Axial Length";
	constexpr const char* PATTERN_ANTERIOR_LT_NAME = "Lens Thickness";
	constexpr const char* PATTERN_CALIBRATION_POINT_NAME = "Calibration Point";
	constexpr const char* PATTERN_TOPOGRAPHY_NAME = "Topography";

	enum class OctScanSpeed : int {
		UNKNOWN = 0,
		SLOW = 1,
		NORMAL = 2,
		FAST = 3,
		FASTER = 4,
		N_SCAN_SPEED_MODE = 4
	};

	constexpr int OCT_SCAN_SPEED_LEVELS = 4;

	// Index of a speed level in the per-speed tables; any other value counts as FAST.
	constexpr int octScanSpeedIndex(OctScanSpeed speed) {
		switch (speed) {
		case OctScanSpeed::SLOW: return 0;
		case OctScanSpeed::NORMAL: return 1;
		case OctScanSpeed::FASTER: return 3;
		default: return 2;
		}
	}

	enum class OctCompensationLensMode : int {
		Zero = 0,
		Minus,
		Plus
	};

	enum class OctPatternCode : int {
		UNKNOWN = 0,
		CALIBRATION_POINT = 1,
		MACULAR_POINT = 1001,
		MACULAR_LINE = 1002, 
		MACULAR_CROSS = 1003, 
		MACULAR_RASTER = 1004,
		MACULAR_RADIAL = 1005,
		MACULAR_CUBE = 1007, 
		MACULAR_ANGIO = 1108,
		MACULAR_MULTI_LINE = 1009,
		MACULAR_CROSS_LINE = 1010,
		DISC_POINT = 2001,
		DISC_LINE = 2002,
		DISC_CROSS = 2003,
		DISC_RASTER = 2004,
		DISC_RADIAL = 2005, 
		DISC_CIRCLE = 2006, 
		DISC_CUBE = 2007, 
		DISC_ANGIO = 2108, 
		DISC_MULTI_LINE = 2009,
		DISC_CROSS_LINE = 2010,
		FUNDUS_POINT = 3001,
		FUNDUS_LINE = 3002,
		FUNDUS_CROSS = 3003,
		FUNDUS_RASTER = 3004,
		FUNDUS_RADIAL = 3005,
		FUNDUS_CUBE = 3007,
		FUNDUS_ANGIO = 3108, 
		FUNDUS_MULTI_LINE = 3009,
		FUNDUS_CROSS_LINE = 3010,
		FUNDUS_FULL_LINE = 3202,
		FUNDUS_FULL_MULTI = 3209,
		FUNDUS_FULL_CROSS = 3210,
		ANTERIOR_POINT = 4001,
		ANTERIOR_LINE = 4002,
		ANTERIOR_CROSS = 4003,
		ANTERIOR_RADIAL = 4005,
		ANTERIOR_CUBE = 4007,
		ANTERIOR_ANGIO = 4108,
		ANTERIOR_CROSS_LINE = 4010,
		ANTERIOR_FULL_LINE = 4202,
		ANTERIOR_FULL_RADIAL = 4205,
		ANTERIOR_FULL_CROSS = 4210,
		ANTERIOR_CHAMBER = 4302,
	};

	enum class OctPatternType : int {
		UNKNOWN = 0, 
		POINT = 1, 
		LINE = 2,
		CROSS = 3,
		RASTER = 4,
		RADIAL = 5,
		CIRCLE = 6,
		CUBE = 7,
		ANGIO = 8,
		MULTI_LINE = 9,
		CROSS_LINE = 10,
		VERT_LINE = 102, 
		VERT_RASTER = 104,
		VERT_CUBE = 107,
		VERT_ANGIO = 108, 
		VERT_MULTI_LINE = 109,
	};

	enum class OctScanDirection : int {
		X_TO_Y = 0,
		Y_TO_X = 1,
	};

	enum class OctAscanSize : int {
		UNKNOWN = 0,
		ASCAN_256 = 256,
		ASCAN_384 = 384,
		ASCAN_512 = 512,
		ASCAN_1024 = 1024,
		ASCAN_2048 = 2048,
		ASCAN_4096 = 4096,
		ASCAN_8192 = 8192,
	};

	enum class OctBscanSize : int {
		UNKNOWN = 0,
		BSCAN_1 = 1,
		BSCAN_10 = 10,
		BSCAN_12 = 12,
		BSCAN_18 = 18,
		BSCAN_24 = 24,
		BSCAN_64 = 64,
		BSCAN_96 = 96,
		BSCAN_128 = 128,
		BSCAN_256 = 256,
		BSCAN_384 = 384,
		BSCAN_512 = 512,
		BSCAN_768 = 768,
		BSCAN_1024 = 1024,
	};

	enum class LineTraceType {
		Line = 0,
		Radial,
		Circle,
		HorzRaster,
		VertRaster,
		HorzRasterFast,
		VertRasterFast
	};

}