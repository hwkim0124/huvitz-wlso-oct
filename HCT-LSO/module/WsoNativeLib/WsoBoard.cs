
using System.Runtime.InteropServices;
using System.Security.RightsManagement;

namespace WsoNativeLib
{
    public static class  WsoBoard
    {
        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct DispersionCalibration
        {
            public double a2;
            public double a3;
            public double a4;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct SpectrometerCalibration
        {
            public double a0;
            public double a1;
            public double a2;
            public double a3;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct OctGalvanometerCalibration
        {
            public float offsetX;
            public float offsetY;
            public float rangeX;
            public float rangeY;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct SldCalibration
        {
            public ushort pdCurrMax;
            public ushort pdCurrMin;
            public ushort sldCurrMax;
            public ushort sldCurrMin;
            public ushort refEpdMax;
            public ushort refEpdMin;

            public ushort rmonHighCode;
            public ushort rmonLowCode1;
            public ushort rmonLowCode2;
            public ushort rmonRsiCode;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LedCalibration
        {
            public ushort whiteIntensity;
            public ushort retinaIrIntensity;
            public ushort anteriorIrIntensity1;
            public ushort anteriorIrIntensity2;
            public ushort blueIntensity;
            public ushort greenIntensity;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct DiopterCalibration
        {
            public int octFocusZeroPos;
            public int lsoFocusZeroPos;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct FilterCalibration
        {
            public int inPos;
            public int outPos;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoFilterCalibration
        {
            public int colorModePos;
            public int blueFafPos;
            public int greenFafPos;
            public int icgaPos;
            public int reserved;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct MotorCalibration
        {
            public int referRetinaOriginPos;
            public int referCorneaOriginPos;
            public int polarOriginPos;
            public int lsoFocusZeroDioptPos;
            public int octFocusZeroDioptPos;

            public FilterCalibration returnMirror;
            public FilterCalibration octAnteriorLens;
            public LsoFilterCalibration lsoFilter;
        }

        // LSO slit calibration (calibration block 6). Mirrors WsoDomain/BoardDefines.h.
        public const int LSO_SLIT_CAL_POINTS_MAX = 64;
        public const int LSO_SLIT_CAL_PROFILES_MAX = 16;
        public const int LSO_SLIT_TIMING_MODES = 2;        // 0: preview, 1: capture
        public const int LSO_SLIT_FIT_COEFFS_MAX = 6;
        public const int LSO_SLIT_CAPTURE_MODES_MAX = 8;   // fundus imaging modes 0..6 + 1 spare
        public const int LSO_SLIT_CAL_DATE_SIZE = 16;
        public const int LSO_SLIT_SLOT_TAG_SIZE = 8;

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitCalPoint
        {
            public double sensorRow;    // full-resolution physical sensor row
            public double galvoDac;     // LSO galvano DAC code, -32768..32767
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitScannerSettings
        {
            public double opticalCenterRow;
            public double mechAngleMaxDeg;
            public int sensorPhysicalRows;
            public byte cameraTypeId;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitCalFit
        {
            [MarshalAs(UnmanagedType.ByValArray, ArraySubType = UnmanagedType.R8, SizeConst = LSO_SLIT_FIT_COEFFS_MAX)]
            public double[] coefficients;
            public double r2;
            public double rmse;
            public double maxResidual;
            public byte modelType;
            public byte coeffCount;
            public byte isValid;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitHwTiming
        {
            public int slitOffsetRows;
            public float galvanoDelayUs;
            public float galvanoDecelUs;
            public float cameraTrigDelayUs;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitCameraReadout
        {
            public ushort roiOffsetY;
            public ushort roiHeight;
            public byte binningY;
            public byte reverseY;
            public byte driveModeId;
            public byte readoutFlags;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitSyncPolicy
        {
            public float timeStepUs;
            public ushort preMoveDelayUs;
            public byte sequenceMode;       // 0: TRIG_FIRST, 1: GALVANO_FIRST
            public byte trajectoryMode;     // 0: linear DAC sweep, 1: calibrated FOV curve
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitBasePattern
        {
            public short galvanoStartPos;
            public short galvanoEndPos;
            public ushort sampleSize;
            public ushort subframeSize;
            public ushort leadInSamples;
            public ushort leadOutSamples;
            public ushort ledOnPosIndex;
            public ushort ledOffPosIndex;
            public short prescanPosRewindOffset;
            public short preMoveOffset;
            public ushort acqFrameSize;
            public byte trigSrc;            // 0: color camera, 1: IR camera
            public byte acqMode;            // 0: continuous, 1: fixed frame
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitTiming
        {
            public byte valid;
            public byte modeId;             // 0: preview, 1: capture
            public ushort slitHeightRows;
            public float exposureTimeUs;
            public LsoSlitHwTiming hwCal;
            public LsoSlitCameraReadout readout;
            public LsoSlitSyncPolicy syncPolicy;
            public LsoSlitBasePattern basePattern;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitDiopterComp
        {
            public float scaleK1;
            public float scaleK2;
            public float centerShiftK1;
            public float focusStepsPerDiopter;
            public byte compEnable;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitCalProfile
        {
            public uint profileValid;
            public ushort pointCount;
            public byte selectedModelType;
            public byte lightSourceId;

            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = LSO_SLIT_CAL_DATE_SIZE)]
            public string calDate;          // "YYYYMMDD_HHMMSS"

            public LsoSlitScannerSettings scanner;
            public LsoSlitCalFit fit;

            [MarshalAs(UnmanagedType.ByValArray, ArraySubType = UnmanagedType.Struct, SizeConst = LSO_SLIT_TIMING_MODES)]
            public LsoSlitTiming[] timing;

            public LsoSlitDiopterComp diopterComp;

            [MarshalAs(UnmanagedType.ByValArray, ArraySubType = UnmanagedType.Struct, SizeConst = LSO_SLIT_CAL_POINTS_MAX)]
            public LsoSlitCalPoint[] points;

            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = LSO_SLIT_SLOT_TAG_SIZE)]
            public string slotTag;

            public static LsoSlitCalProfile Create()
            {
                return new LsoSlitCalProfile
                {
                    calDate = string.Empty,
                    fit = new LsoSlitCalFit { coefficients = new double[LSO_SLIT_FIT_COEFFS_MAX] },
                    timing = new LsoSlitTiming[LSO_SLIT_TIMING_MODES],
                    points = new LsoSlitCalPoint[LSO_SLIT_CAL_POINTS_MAX],
                    slotTag = string.Empty,
                };
            }
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitModeSlotMap
        {
            public byte previewSlot;

            [MarshalAs(UnmanagedType.ByValArray, ArraySubType = UnmanagedType.U1, SizeConst = LSO_SLIT_CAPTURE_MODES_MAX)]
            public byte[] captureSlot;

            public byte mapInitialized;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct LsoSlitCalibration
        {
            public byte activeProfileIdx;

            [MarshalAs(UnmanagedType.ByValArray, ArraySubType = UnmanagedType.Struct, SizeConst = LSO_SLIT_CAL_PROFILES_MAX)]
            public LsoSlitCalProfile[] profiles;

            public LsoSlitModeSlotMap modeSlotMap;

            // The marshaller does not allocate the fixed-size arrays of a struct made with new().
            public static LsoSlitCalibration Create()
            {
                var profiles = new LsoSlitCalProfile[LSO_SLIT_CAL_PROFILES_MAX];
                for (int i = 0; i < profiles.Length; ++i)
                {
                    profiles[i] = LsoSlitCalProfile.Create();
                }

                return new LsoSlitCalibration
                {
                    profiles = profiles,
                    modeSlotMap = new LsoSlitModeSlotMap { captureSlot = new byte[LSO_SLIT_CAPTURE_MODES_MAX] },
                };
            }
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct SystemCalibration
        {
            public DispersionCalibration dispersionRetina;
            public DispersionCalibration dispersionCornea;
            public SpectrometerCalibration spectrometer;
            public OctGalvanometerCalibration octGalvano;
            public SldCalibration sldParam;
            public LedCalibration ledParam;
            public MotorCalibration motorParam;
            public LsoSlitCalibration lsoSlit;

            public static SystemCalibration Create()
            {
                return new SystemCalibration { lsoSlit = LsoSlitCalibration.Create() };
            }
        }
    }
    
}