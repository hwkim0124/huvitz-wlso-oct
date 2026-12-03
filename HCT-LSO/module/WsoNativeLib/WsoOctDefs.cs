using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;

namespace WsoNativeLib
{
    using static WsoNativeLib.WsoDomain;

    public static class WsoOctDefs
    {
        // Constant Definitions 
        ////////////////////////////////////////////////////////////////////////////////////////////
        // One value per image column, so as wide as the widest B-scan. Mirror of
        // OCT_SEGM_IMAGE_WIDTH_MAX (WsoDomain/OctScanSegm.h); OctAnalysis.VerifyStructSizes()
        // checks the structs sized by it against the native ones.
        public const int SEGM_IMAGE_WIDTH_MAX = 8192;
        public const int OCT_SPECTROMETER_COEFFS_SIZE = 4;
        public const int OCT_DISPERSION_PHASE_SHIFT_COEFFS_SIZE = 3;

        public const int LINE_CAMERA_CCD_PIXELS = 2048;
        public const int LINE_CAMERA_PIXEL_VALUE_MAX = 4095;
        public const int SPECTRO_CALIB_BSCAN_WIDTH = 1024;


        // Enum Definitions
        /////////////////////////////////////////////////////////////////////////////////////////////
        public enum OctPatternCode : int
        {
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

        public enum OctPatternType : int
        {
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
            VERT_CROSS_LINE = 110,
        };
        public enum OctScanDirection : int
        {
            X_TO_Y = 0,
            Y_TO_X = 1
        };

        public enum OctScanSpeed : int
        {
            UNKNOWN = 0,
            SLOW = 1,
            NORMAL = 2,
            FAST = 3,
            FASTER = 4
        }
    }
}
