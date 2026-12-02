using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading.Tasks;

namespace WsoNativeLib
{
    public static class WsoConfig
    {
        // Mirror of CorneaCameraConfigParam (WsoDomain/SysConfigDefines.h): keep the field
        // order identical; Configuration.VerifyStructSizes() asserts the size.
        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct CorneaCameraConfigParam
        {
            public float again_left ;
            public float again_right;
            public float again_lower;
            public float dgain_left;
            public float dgain_right;
            public float dgain_lower;
            public float exposTime_left;
            public float exposTime_right;
            public float exposTime_lower;
            // Shift of each camera's frame image inside the preview display, in frame pixels
            // (+x right, +y down). Display only.
            public int shiftX_left;
            public int shiftY_left;
            public int shiftX_right;
            public int shiftY_right;
            public int shiftX_lower;
            public int shiftY_lower;


            public CorneaCameraConfigParam()
            {
                again_left = 1.0f;
                again_right = 1.0f;
                again_lower = 1.0f;
                dgain_left = 1.0f;
                dgain_right = 1.0f;
                dgain_lower = 1.0f;
                exposTime_left = 1.0f;
                exposTime_right = 1.0f;
                exposTime_lower = 1.0f;
                shiftX_left = 0;
                shiftY_left = 0;
                shiftX_right = 0;
                shiftY_right = 0;
                shiftX_lower = 0;
                shiftY_lower = 0;
            }
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct RetinaCameraConfigParam
        {
            public float again;
            public float dgain;
            public float exposTime;
            public RetinaCameraConfigParam()
            {
                again = 1.0f;
                dgain = 1.0f;
                exposTime = 1.0f;
            }
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct FixationPoint
        {
            public int x;
            public int y;
        }

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
        public struct InternalFixationPreset
        {
            [MarshalAs(UnmanagedType.I1)]
            public bool useLcdFix;
            [MarshalAs(UnmanagedType.I1)]
            public bool useBlinkMode;

            public int blinkPeriod;
            public int blinkOnTime;
            public int brightness;
            public int fixationType;

            public FixationPoint centerOD;
            public FixationPoint fundusOD;
            public FixationPoint scanDiscOD;
            public FixationPoint leftCenterOD;
            public FixationPoint leftTopOD;
            public FixationPoint leftBottomOD;
            public FixationPoint rightCenterOD;
            public FixationPoint rightTopOD;
            public FixationPoint rightBottomOD;

            public FixationPoint centerOS;
            public FixationPoint fundusOS;
            public FixationPoint scanDiscOS;
            public FixationPoint leftCenterOS;
            public FixationPoint leftTopOS;
            public FixationPoint leftBottomOS;
            public FixationPoint rightCenterOS;
            public FixationPoint rightTopOS;
            public FixationPoint rightBottomOS;
        }
    }
}
