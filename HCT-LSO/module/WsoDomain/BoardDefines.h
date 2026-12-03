#pragma once

namespace wso_domain
{
    struct DispersionCalibration
    {
        double a2;
        double a3;
        double a4;
    };

    struct SpectrometerCalibration
    {
        double a0;
        double a1;
        double a2;
        double a3;
    };

    struct OctGalvanometerCalibration
    {
        float offsetX;
        float offsetY;
        float rangeX;
        float rangeY;
    };

    struct SldCalibration
    {
        unsigned short pdCurrMax;
        unsigned short pdCurrMin;
        unsigned short sldCurrMax;
        unsigned short sldCurrMin;
        unsigned short refEpdMax;
        unsigned short refEpdMin;

        unsigned short rmonHighCode;
        unsigned short rmonLowCode1;
        unsigned short rmonLowCode2;
        unsigned short rmonRsiCode;
    };

    struct LedCalibration
    {
        unsigned short whiteIntensity;
        unsigned short retinaIrIntensity;
        unsigned short anteriorIrIntensity1;
        unsigned short anteriorIrIntensity2;
        unsigned short blueIntensity;
        unsigned short greenIntensity;
    };

    struct FilterCalibration
    {
        int inPos;
        int outPos;
    };

    struct LsoFilterCalibration
    {
        int colorModePos;
        int blueFafPos;
        int greenFafPos;
        int icgaPos;
        int reserved;
    };

    struct MotorCalibration
    {
        int referRetinaOriginPos;
        int referCorneaOriginPos;
        int polarOriginPos;
        int lsoFocusZeroDioptPos;
        int octFocusZeroDioptPos;
        FilterCalibration returnMirror;
        FilterCalibration octAnteriorLens;
        LsoFilterCalibration lsoFilter;
    };

    // LSO slit calibration: domain view of calibration block 6 (CalBlk6_st, lso_slit_calblock.h).
    // Mirrored by WsoNativeLib/WsoBoard.cs; ID values (SLIT_CAM_TYPE_*, SLIT_LIGHT_*, SLIT_FIT_*,
    // SLIT_RO_FLAG_*) are the firmware ones.
    constexpr int LSO_SLIT_CAL_POINTS_MAX = 64;
    constexpr int LSO_SLIT_CAL_PROFILES_MAX = 16;
    constexpr int LSO_SLIT_TIMING_MODES = 2;        // 0: preview, 1: capture
    constexpr int LSO_SLIT_FIT_COEFFS_MAX = 6;      // up to 5th-order polynomial
    constexpr int LSO_SLIT_CAPTURE_MODES_MAX = 8;   // fundus imaging modes 0..6 + 1 spare
    constexpr int LSO_SLIT_CAL_DATE_SIZE = 16;
    constexpr int LSO_SLIT_SLOT_TAG_SIZE = 8;

    struct LsoSlitCalPoint
    {
        double sensorRow;   // full-resolution physical sensor row
        double galvoDac;    // LSO galvano DAC code, -32768..32767
    };

    struct LsoSlitScannerSettings
    {
        double opticalCenterRow;    // full-resolution physical row
        double mechAngleMaxDeg;
        int sensorPhysicalRows;
        unsigned char cameraTypeId;
    };

    struct LsoSlitCalFit
    {
        double coefficients[LSO_SLIT_FIT_COEFFS_MAX];   // c0..c5, unused for cubic spline
        double r2;
        double rmse;            // DAC counts
        double maxResidual;     // DAC counts
        unsigned char modelType;
        unsigned char coeffCount;
        unsigned char isValid;
    };

    struct LsoSlitHwTiming
    {
        int slitOffsetRows;         // slit center offset at row 0, may be negative
        float galvanoDelayUs;
        float galvanoDecelUs;
        float cameraTrigDelayUs;    // GALVANO_FIRST only
    };

    struct LsoSlitCameraReadout
    {
        unsigned short roiOffsetY;  // full-resolution rows, 0 = full frame
        unsigned short roiHeight;   // rows read out, 0 = full / binningY
        unsigned char binningY;     // 1, 2 or 4 (0 treated as 1)
        unsigned char reverseY;
        unsigned char driveModeId;
        unsigned char readoutFlags;
    };

    struct LsoSlitSyncPolicy
    {
        float timeStepUs;               // galvano DAC sample period, 10 or 20
        unsigned short preMoveDelayUs;  // GALVANO_FIRST only
        unsigned char sequenceMode;     // 0: TRIG_FIRST, 1: GALVANO_FIRST
        unsigned char trajectoryMode;   // 0: linear DAC sweep, 1: calibrated FOV curve
    };

    struct LsoSlitBasePattern
    {
        short galvanoStartPos;
        short galvanoEndPos;
        unsigned short sampleSize;      // DAC trajectory samples, 0 = unset
        unsigned short subframeSize;
        unsigned short leadInSamples;
        unsigned short leadOutSamples;
        unsigned short ledOnPosIndex;
        unsigned short ledOffPosIndex;
        short prescanPosRewindOffset;
        short preMoveOffset;
        unsigned short acqFrameSize;    // frames in fixed-frame mode
        unsigned char trigSrc;          // 0: color camera, 1: IR camera
        unsigned char acqMode;          // 0: continuous, 1: fixed frame
    };

    // Timing and pattern of one operating mode.
    struct LsoSlitTiming
    {
        unsigned char valid;
        unsigned char modeId;           // 0: preview, 1: capture
        unsigned short slitHeightRows;  // full-resolution rows, 0 = unset
        float exposureTimeUs;           // 0 = camera default
        LsoSlitHwTiming hwCal;
        LsoSlitCameraReadout readout;
        LsoSlitSyncPolicy syncPolicy;
        LsoSlitBasePattern basePattern;
    };

    // Radial magnification and center shift against focus diopter.
    struct LsoSlitDiopterComp
    {
        float scaleK1;              // 1/D
        float scaleK2;              // 1/D^2
        float centerShiftK1;        // rows/D
        float focusStepsPerDiopter; // LSO focus motor steps from the 0D position
        unsigned char compEnable;
    };

    // Calibration of one (cameraTypeId, lightSourceId) pair.
    struct LsoSlitCalProfile
    {
        unsigned int profileValid;
        unsigned short pointCount;      // valid entries in points[]
        unsigned char selectedModelType;
        unsigned char lightSourceId;
        char calDate[LSO_SLIT_CAL_DATE_SIZE];   // "YYYYMMDD_HHMMSS"
        LsoSlitScannerSettings scanner;
        LsoSlitCalFit fit;
        LsoSlitTiming timing[LSO_SLIT_TIMING_MODES];
        LsoSlitDiopterComp diopterComp;
        LsoSlitCalPoint points[LSO_SLIT_CAL_POINTS_MAX];
        char slotTag[LSO_SLIT_SLOT_TAG_SIZE];   // optional label, e.g. "BFAF"
    };

    // Profile slot of each fundus mode, 0..15 or 0xFF (unassigned).
    struct LsoSlitModeSlotMap
    {
        unsigned char previewSlot;
        unsigned char captureSlot[LSO_SLIT_CAPTURE_MODES_MAX];
        unsigned char mapInitialized;   // 0: treat every slot as unassigned
    };

    struct LsoSlitCalibration
    {
        unsigned char activeProfileIdx;
        LsoSlitCalProfile profiles[LSO_SLIT_CAL_PROFILES_MAX];
        LsoSlitModeSlotMap modeSlotMap;
    };

    static_assert(sizeof(LsoSlitCalProfile) == 1312, "LsoSlitCalProfile layout changed; update the C# mirror");
    static_assert(sizeof(LsoSlitCalibration) == 21016, "LsoSlitCalibration layout changed; update the C# mirror");

    struct SystemCalibration
    {
        DispersionCalibration dispersionRetina;
        DispersionCalibration dispersionCornea;
        SpectrometerCalibration spectrometer;
        OctGalvanometerCalibration octGalvano;
        SldCalibration sldParam;
        LedCalibration ledParam;
        MotorCalibration motorParam;
        LsoSlitCalibration lsoSlit;
    };
}