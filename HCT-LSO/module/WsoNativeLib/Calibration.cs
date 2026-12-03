using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading.Tasks;
using static WsoNativeLib.WsoBoard;

namespace WsoNativeLib
{
    using static WsoNativeLib.LibraryConfig;

    public static class Calibration
    {
        const string LibraryName = WsoSystemDllPath;

        // P/Invoke declarations
        //////////////////////////////////////////////////////////////////////////
        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool fetchSystemCalibration(out SystemCalibration calib, [MarshalAs(UnmanagedType.I1)] bool reload);

        [DllImport(LibraryName)]
        [return: MarshalAs(UnmanagedType.I1)]
        private static extern bool applySystemCalibration(ref SystemCalibration calib, [MarshalAs(UnmanagedType.I1)] bool write);

        [DllImport(LibraryName)]
        private static extern int getSystemCalibrationStructSize();


        private static bool _structSizesVerified = false;

        // Public methods
        //////////////////////////////////////////////////////////////////////////

        /// <summary>
        /// Asserts that the C# mirror of SystemCalibration has the native size. Called before
        /// the struct crosses the boundary; throws on a mismatch instead of corrupting memory.
        /// </summary>
        public static void VerifyStructSizes()
        {
            if (_structSizesVerified)
            {
                return;
            }
            int nativeSize = getSystemCalibrationStructSize();
            int managedSize = Marshal.SizeOf<SystemCalibration>();
            if (nativeSize != managedSize)
            {
                throw new InvalidOperationException($"SystemCalibration size mismatch: native {nativeSize}, managed {managedSize}");
            }
            _structSizesVerified = true;
        }

        public static bool FetchSystemCalibration(out SystemCalibration calib, bool reload)
        {
            VerifyStructSizes();
            return fetchSystemCalibration(out calib, reload);
        }

        public static bool ApplySystemCalibration(ref SystemCalibration calib, bool write)
        {
            VerifyStructSizes();
            return applySystemCalibration(ref calib, write);
        }
    }
}
