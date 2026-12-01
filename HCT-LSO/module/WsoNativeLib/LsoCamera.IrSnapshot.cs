using System;
using System.Runtime.InteropServices;

namespace WsoNativeLib
{
    public enum Cam3IrSnapshotResult : int
    {
        Ok = 0, NoSnapshot = 1, NoPreviewFrame = 2, UnsupportedPixelFormat = 3,
        BufferTooSmall = 4, InvalidArgument = 5, InternalError = 6, RuntimeUnavailable = 7
    }

    public sealed record Cam3IrSnapshot(int Width, int Height, int Stride, byte[] Pixels);

    public static partial class LsoCamera
    {
        [DllImport(LibraryName, CallingConvention = CallingConvention.StdCall, ExactSpelling = true)]
        private static extern Cam3IrSnapshotResult freezeLsoFundusIrSnapshot(out ulong attemptId);
        [DllImport(LibraryName, CallingConvention = CallingConvention.StdCall, ExactSpelling = true)]
        private static extern Cam3IrSnapshotResult getLsoFundusIrSnapshot(ulong attemptId, [Out] byte[]? dst,
            uint capacity, out uint side, out uint requiredBytes);
        [DllImport(LibraryName, CallingConvention = CallingConvention.StdCall, ExactSpelling = true)]
        private static extern Cam3IrSnapshotResult clearLsoFundusIrSnapshot(ulong expectedAttemptId);
        [DllImport(LibraryName, CallingConvention = CallingConvention.StdCall, ExactSpelling = true)]
        private static extern Cam3IrSnapshotResult invalidateLsoFundusIrSnapshotContext();

        public static Cam3IrSnapshotResult FreezeFundusIrSnapshot(out ulong attemptId)
        {
            attemptId = 0;
            try { return freezeLsoFundusIrSnapshot(out attemptId); }
            catch (Exception e) when (e is DllNotFoundException or EntryPointNotFoundException)
            { return Cam3IrSnapshotResult.RuntimeUnavailable; }
        }

        public static Cam3IrSnapshotResult GetFundusIrSnapshot(ulong attemptId, out Cam3IrSnapshot? image)
        {
            image = null;
            try
            {
                var result = getLsoFundusIrSnapshot(attemptId, null, 0, out uint side, out uint required);
                if (result != Cam3IrSnapshotResult.BufferTooSmall)
                    return result == Cam3IrSnapshotResult.Ok ? Cam3IrSnapshotResult.InternalError : result;
                int width = checked((int)side);
                int stride = checked(4 * width);
                int length = checked(stride * width);
                if (width == 0 || required != length) return Cam3IrSnapshotResult.InternalError;
                byte[] pixels = new byte[length];
                result = getLsoFundusIrSnapshot(attemptId, pixels, required, out uint actualSide, out uint actualBytes);
                if (result != Cam3IrSnapshotResult.Ok) return result;
                if (side != actualSide || actualBytes != required) return Cam3IrSnapshotResult.InternalError;
                image = new Cam3IrSnapshot(width, width, stride, pixels);
                return Cam3IrSnapshotResult.Ok;
            }
            catch (Exception e) when (e is DllNotFoundException or EntryPointNotFoundException)
            { return Cam3IrSnapshotResult.RuntimeUnavailable; }
            catch (Exception e) when (e is OverflowException or OutOfMemoryException)
            { return Cam3IrSnapshotResult.InternalError; }
        }

        public static Cam3IrSnapshotResult ClearFundusIrSnapshot(ulong expectedAttemptId)
        {
            try { return clearLsoFundusIrSnapshot(expectedAttemptId); }
            catch (Exception e) when (e is DllNotFoundException or EntryPointNotFoundException)
            { return Cam3IrSnapshotResult.RuntimeUnavailable; }
        }

        public static Cam3IrSnapshotResult InvalidateFundusIrSnapshotContext()
        {
            try { return invalidateLsoFundusIrSnapshotContext(); }
            catch (Exception e) when (e is DllNotFoundException or EntryPointNotFoundException)
            { return Cam3IrSnapshotResult.RuntimeUnavailable; }
        }
    }
}
